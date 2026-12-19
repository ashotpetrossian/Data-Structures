#pragma once

#include <cstddef>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ds::sequences {

// Dynamically resizing Circular Deque / Ring Buffer backed by raw uninitialized storage
// (std::allocator + std::construct_at / std::destroy_at).
// Supports non-default-constructible T, immediate destruction on pop, self-aliasing growth
// (e.g., push_back(front())), strong exception safety, full Rule-of-5, and O(1) amortized ends.
template <typename T>
class RingBuffer {
public:
    explicit RingBuffer(std::size_t initial_capacity = 0) {
        if (initial_capacity > 0) {
            std::allocator<T> alloc;
            data_ = std::allocator_traits<std::allocator<T>>::allocate(alloc, initial_capacity);
            cap_ = initial_capacity;
        }
    }

    RingBuffer(const RingBuffer& other) {
        if (other.size_ == 0) {
            return;
        }
        std::allocator<T> alloc;
        data_ = std::allocator_traits<std::allocator<T>>::allocate(alloc, other.size_);
        cap_ = other.size_;
        std::size_t built = 0;
        try {
            for (; built < other.size_; ++built) {
                std::construct_at(data_ + built, other.at_unchecked(built));
            }
            size_ = built;
        } catch (...) {
            for (std::size_t j = 0; j < built; ++j) {
                std::destroy_at(data_ + j);
            }
            std::allocator_traits<std::allocator<T>>::deallocate(alloc, data_, cap_);
            data_ = nullptr;
            cap_ = 0;
            throw;
        }
    }

    RingBuffer& operator=(const RingBuffer& other) {
        if (this != &other) {
            RingBuffer copy(other);
            swap(copy);
        }
        return *this;
    }

    RingBuffer(RingBuffer&& other) noexcept
        : data_(other.data_), cap_(other.cap_), head_(other.head_), size_(other.size_) {
        other.data_ = nullptr;
        other.cap_ = 0;
        other.head_ = 0;
        other.size_ = 0;
    }

    RingBuffer& operator=(RingBuffer&& other) noexcept {
        if (this != &other) {
            release();
            data_ = other.data_;
            cap_ = other.cap_;
            head_ = other.head_;
            size_ = other.size_;
            other.data_ = nullptr;
            other.cap_ = 0;
            other.head_ = 0;
            other.size_ = 0;
        }
        return *this;
    }

    ~RingBuffer() noexcept { release(); }

    void swap(RingBuffer& other) noexcept {
        using std::swap;
        swap(data_, other.data_);
        swap(cap_, other.cap_);
        swap(head_, other.head_);
        swap(size_, other.size_);
    }

    void reserve(std::size_t new_cap) {
        if (new_cap > cap_) {
            reallocate(new_cap);
        }
    }

    template <typename... Args>
    T& emplace_back(Args&&... args) {
        if (size_ < cap_) {
            const std::size_t slot = index_at(size_);
            T* ptr = std::construct_at(data_ + slot, std::forward<Args>(args)...);
            ++size_;
            return *ptr;
        }

        // Grow safely: construct new element into new_data FIRST while aliased args inside data_
        // remain live, then transfer existing elements with rollback on throw.
        const std::size_t new_cap = next_capacity();
        std::allocator<T> alloc;
        T* new_data = std::allocator_traits<std::allocator<T>>::allocate(alloc, new_cap);
        try {
            std::construct_at(new_data + size_, std::forward<Args>(args)...);
        } catch (...) {
            std::allocator_traits<std::allocator<T>>::deallocate(alloc, new_data, new_cap);
            throw;
        }

        std::size_t built = 0;
        try {
            for (; built < size_; ++built) {
                std::construct_at(new_data + built, std::move_if_noexcept(at_unchecked(built)));
            }
        } catch (...) {
            for (std::size_t j = 0; j < built; ++j) {
                std::destroy_at(new_data + j);
            }
            std::destroy_at(new_data + size_);
            std::allocator_traits<std::allocator<T>>::deallocate(alloc, new_data, new_cap);
            throw;
        }

        destroy_and_deallocate_current();
        data_ = new_data;
        cap_ = new_cap;
        head_ = 0;
        ++size_;
        return data_[size_ - 1];
    }

    template <typename... Args>
    T& emplace_front(Args&&... args) {
        if (size_ < cap_) {
            const std::size_t new_head = (head_ == 0) ? (cap_ - 1) : (head_ - 1);
            T* ptr = std::construct_at(data_ + new_head, std::forward<Args>(args)...);
            head_ = new_head;
            ++size_;
            return *ptr;
        }

        // Grow safely: construct new front element at new_data[0] BEFORE destroying old data_.
        const std::size_t new_cap = next_capacity();
        std::allocator<T> alloc;
        T* new_data = std::allocator_traits<std::allocator<T>>::allocate(alloc, new_cap);
        try {
            std::construct_at(new_data, std::forward<Args>(args)...);
        } catch (...) {
            std::allocator_traits<std::allocator<T>>::deallocate(alloc, new_data, new_cap);
            throw;
        }

        std::size_t built = 0;
        try {
            for (; built < size_; ++built) {
                std::construct_at(new_data + 1 + built, std::move_if_noexcept(at_unchecked(built)));
            }
        } catch (...) {
            for (std::size_t j = 0; j <= built; ++j) {
                std::destroy_at(new_data + j);
            }
            std::allocator_traits<std::allocator<T>>::deallocate(alloc, new_data, new_cap);
            throw;
        }

        destroy_and_deallocate_current();
        data_ = new_data;
        cap_ = new_cap;
        head_ = 0;
        ++size_;
        return data_[0];
    }

    void push_back(const T& value) { (void)emplace_back(value); }
    void push_back(T&& value) { (void)emplace_back(std::move(value)); }

    void push_front(const T& value) { (void)emplace_front(value); }
    void push_front(T&& value) { (void)emplace_front(std::move(value)); }

    void pop_front() {
        if (size_ == 0) {
            throw std::out_of_range("RingBuffer::pop_front: buffer is empty");
        }
        std::destroy_at(data_ + head_);
        head_ = (head_ + 1 == cap_) ? 0 : (head_ + 1);
        --size_;
        if (size_ == 0) {
            head_ = 0;
        }
    }

    void pop_back() {
        if (size_ == 0) {
            throw std::out_of_range("RingBuffer::pop_back: buffer is empty");
        }
        const std::size_t back_slot = index_at(size_ - 1);
        std::destroy_at(data_ + back_slot);
        --size_;
        if (size_ == 0) {
            head_ = 0;
        }
    }

    [[nodiscard]] T& front() {
        if (size_ == 0) throw std::out_of_range("RingBuffer::front: buffer is empty");
        return data_[head_];
    }

    [[nodiscard]] const T& front() const {
        if (size_ == 0) throw std::out_of_range("RingBuffer::front: buffer is empty");
        return data_[head_];
    }

    [[nodiscard]] T& back() {
        if (size_ == 0) throw std::out_of_range("RingBuffer::back: buffer is empty");
        return data_[index_at(size_ - 1)];
    }

    [[nodiscard]] const T& back() const {
        if (size_ == 0) throw std::out_of_range("RingBuffer::back: buffer is empty");
        return data_[index_at(size_ - 1)];
    }

    [[nodiscard]] T& at(std::size_t idx) {
        if (idx >= size_) throw std::out_of_range("RingBuffer::at: index out of range");
        return at_unchecked(idx);
    }

    [[nodiscard]] const T& at(std::size_t idx) const {
        if (idx >= size_) throw std::out_of_range("RingBuffer::at: index out of range");
        return at_unchecked(idx);
    }

    void clear() noexcept {
        for (std::size_t i = 0; i < size_; ++i) {
            std::destroy_at(data_ + index_at(i));
        }
        head_ = 0;
        size_ = 0;
    }

    [[nodiscard]] std::vector<T> to_vector() const {
        std::vector<T> out;
        out.reserve(size_);
        for (std::size_t i = 0; i < size_; ++i) {
            out.push_back(at_unchecked(i));
        }
        return out;
    }

    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] std::size_t capacity() const noexcept { return cap_; }
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }

private:
    [[nodiscard]] std::size_t index_at(std::size_t offset) const noexcept {
        const std::size_t to_end = cap_ - head_;
        return (offset < to_end) ? (head_ + offset) : (offset - to_end);
    }

    [[nodiscard]] T& at_unchecked(std::size_t idx) noexcept { return data_[index_at(idx)]; }
    [[nodiscard]] const T& at_unchecked(std::size_t idx) const noexcept {
        return data_[index_at(idx)];
    }

    [[nodiscard]] std::size_t next_capacity() const {
        if (cap_ == 0) {
            return 4;
        }
        if (cap_ > std::numeric_limits<std::size_t>::max() / 2) {
            throw std::length_error("RingBuffer: capacity overflow");
        }
        return cap_ * 2;
    }

    void destroy_and_deallocate_current() noexcept {
        for (std::size_t i = 0; i < size_; ++i) {
            std::destroy_at(data_ + index_at(i));
        }
        if (data_ != nullptr) {
            std::allocator<T> alloc;
            std::allocator_traits<std::allocator<T>>::deallocate(alloc, data_, cap_);
        }
    }

    void reallocate(std::size_t new_cap) {
        std::allocator<T> alloc;
        T* new_data = std::allocator_traits<std::allocator<T>>::allocate(alloc, new_cap);
        std::size_t built = 0;
        try {
            for (; built < size_; ++built) {
                std::construct_at(new_data + built, std::move_if_noexcept(at_unchecked(built)));
            }
        } catch (...) {
            for (std::size_t j = 0; j < built; ++j) {
                std::destroy_at(new_data + j);
            }
            std::allocator_traits<std::allocator<T>>::deallocate(alloc, new_data, new_cap);
            throw;
        }

        destroy_and_deallocate_current();
        data_ = new_data;
        cap_ = new_cap;
        head_ = 0;
    }

    void release() noexcept {
        destroy_and_deallocate_current();
        data_ = nullptr;
        cap_ = 0;
        head_ = 0;
        size_ = 0;
    }

    T* data_ = nullptr;
    std::size_t cap_ = 0;
    std::size_t head_ = 0;
    std::size_t size_ = 0;
};

} // namespace ds::sequences
