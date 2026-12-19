#pragma once

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ds::sequences {

// Memory-Efficient XOR Doubly-Linked List storing a single combined link = prev_addr ^ next_addr
// per node (half the link overhead of std::list) while supporting bidirectional traversal and
// O(1) in-place reverse(). Stores prev addresses as std::uintptr_t so freed pointers are never read.
template <typename T>
class XorLinkedList {
    struct Node {
        T value;
        std::uintptr_t link = 0;

        explicit Node(const T& v, std::uintptr_t l = 0) : value(v), link(l) {}
        explicit Node(T&& v, std::uintptr_t l = 0) : value(std::move(v)), link(l) {}
    };

    [[nodiscard]] static std::uintptr_t to_addr(const Node* p) noexcept {
        return reinterpret_cast<std::uintptr_t>(p);
    }

    [[nodiscard]] static Node* from_addr(std::uintptr_t a) noexcept {
        return reinterpret_cast<Node*>(a);
    }

public:
    class const_iterator;

    class iterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = T*;
        using reference = T&;

        iterator() noexcept = default;
        iterator(Node* curr, std::uintptr_t prev_addr, Node* tail) noexcept
            : curr_(curr), prev_addr_(prev_addr), tail_(tail) {}

        [[nodiscard]] reference operator*() const noexcept { return curr_->value; }
        [[nodiscard]] pointer operator->() const noexcept { return &curr_->value; }

        iterator& operator++() noexcept {
            const std::uintptr_t curr_addr = to_addr(curr_);
            curr_ = from_addr(prev_addr_ ^ curr_->link);
            prev_addr_ = curr_addr;
            return *this;
        }

        iterator operator++(int) noexcept {
            iterator tmp = *this;
            ++(*this);
            return tmp;
        }

        iterator& operator--() noexcept {
            if (curr_ == nullptr) {
                curr_ = tail_;
                prev_addr_ = (tail_ == nullptr) ? 0U : tail_->link;
                return *this;
            }
            Node* prev = from_addr(prev_addr_);
            const std::uintptr_t next_addr = to_addr(curr_);
            prev_addr_ = (prev == nullptr) ? 0U : (prev->link ^ next_addr);
            curr_ = prev;
            return *this;
        }

        iterator operator--(int) noexcept {
            iterator tmp = *this;
            --(*this);
            return tmp;
        }

        [[nodiscard]] bool operator==(const iterator& other) const noexcept {
            return curr_ == other.curr_;
        }

    private:
        friend class const_iterator;
        Node* curr_ = nullptr;
        std::uintptr_t prev_addr_ = 0;
        Node* tail_ = nullptr;
    };

    class const_iterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = const T*;
        using reference = const T&;

        const_iterator() noexcept = default;
        const_iterator(const Node* curr, std::uintptr_t prev_addr, const Node* tail) noexcept
            : curr_(curr), prev_addr_(prev_addr), tail_(tail) {}
        const_iterator(const iterator& it) noexcept
            : curr_(it.curr_), prev_addr_(it.prev_addr_), tail_(it.tail_) {}

        [[nodiscard]] reference operator*() const noexcept { return curr_->value; }
        [[nodiscard]] pointer operator->() const noexcept { return &curr_->value; }

        const_iterator& operator++() noexcept {
            const std::uintptr_t curr_addr = to_addr(curr_);
            curr_ = from_addr(prev_addr_ ^ curr_->link);
            prev_addr_ = curr_addr;
            return *this;
        }

        const_iterator operator++(int) noexcept {
            const_iterator tmp = *this;
            ++(*this);
            return tmp;
        }

        const_iterator& operator--() noexcept {
            if (curr_ == nullptr) {
                curr_ = tail_;
                prev_addr_ = (tail_ == nullptr) ? 0U : tail_->link;
                return *this;
            }
            const Node* prev = from_addr(prev_addr_);
            const std::uintptr_t next_addr = to_addr(curr_);
            prev_addr_ = (prev == nullptr) ? 0U : (prev->link ^ next_addr);
            curr_ = prev;
            return *this;
        }

        const_iterator operator--(int) noexcept {
            const_iterator tmp = *this;
            --(*this);
            return tmp;
        }

        [[nodiscard]] bool operator==(const const_iterator& other) const noexcept {
            return curr_ == other.curr_;
        }

    private:
        const Node* curr_ = nullptr;
        std::uintptr_t prev_addr_ = 0;
        const Node* tail_ = nullptr;
    };

    XorLinkedList() noexcept = default;

    XorLinkedList(const XorLinkedList& other) {
        try {
            for (const T& v : other) {
                push_back(v);
            }
        } catch (...) {
            clear();
            throw;
        }
    }

    XorLinkedList& operator=(const XorLinkedList& other) {
        if (this != &other) {
            XorLinkedList copy(other);
            swap(copy);
        }
        return *this;
    }

    XorLinkedList(XorLinkedList&& other) noexcept
        : head_(other.head_), tail_(other.tail_), size_(other.size_) {
        other.head_ = nullptr;
        other.tail_ = nullptr;
        other.size_ = 0;
    }

    XorLinkedList& operator=(XorLinkedList&& other) noexcept {
        if (this != &other) {
            clear();
            head_ = other.head_;
            tail_ = other.tail_;
            size_ = other.size_;
            other.head_ = nullptr;
            other.tail_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }

    ~XorLinkedList() noexcept { clear(); }

    void swap(XorLinkedList& other) noexcept {
        using std::swap;
        swap(head_, other.head_);
        swap(tail_, other.tail_);
        swap(size_, other.size_);
    }

    void push_front(const T& value) { push_front_node(new Node(value)); }
    void push_front(T&& value) { push_front_node(new Node(std::move(value))); }

    void push_back(const T& value) { push_back_node(new Node(value)); }
    void push_back(T&& value) { push_back_node(new Node(std::move(value))); }

    void pop_front() {
        if (head_ == nullptr) {
            throw std::out_of_range("XorLinkedList::pop_front: list is empty");
        }
        Node* old_head = head_;
        const std::uintptr_t old_addr = to_addr(old_head);
        Node* next = from_addr(old_head->link);
        if (next != nullptr) {
            next->link ^= old_addr;
            head_ = next;
        } else {
            head_ = nullptr;
            tail_ = nullptr;
        }
        delete old_head;
        --size_;
    }

    void pop_back() {
        if (tail_ == nullptr) {
            throw std::out_of_range("XorLinkedList::pop_back: list is empty");
        }
        Node* old_tail = tail_;
        const std::uintptr_t old_addr = to_addr(old_tail);
        Node* prev = from_addr(old_tail->link);
        if (prev != nullptr) {
            prev->link ^= old_addr;
            tail_ = prev;
        } else {
            head_ = nullptr;
            tail_ = nullptr;
        }
        delete old_tail;
        --size_;
    }

    void insert(std::size_t pos, const T& value) {
        if (pos > size_) {
            throw std::out_of_range("XorLinkedList::insert: position out of range");
        }
        if (pos == 0) {
            push_front(value);
            return;
        }
        if (pos == size_) {
            push_back(value);
            return;
        }

        std::uintptr_t prev_addr = 0;
        Node* curr = head_;
        for (std::size_t i = 0; i < pos; ++i) {
            const std::uintptr_t curr_addr = to_addr(curr);
            curr = from_addr(prev_addr ^ curr->link);
            prev_addr = curr_addr;
        }

        Node* prev = from_addr(prev_addr);
        const std::uintptr_t curr_addr = to_addr(curr);
        Node* node = new Node(value, prev_addr ^ curr_addr);
        const std::uintptr_t node_addr = to_addr(node);
        prev->link = (prev->link ^ curr_addr) ^ node_addr;
        curr->link = (curr->link ^ prev_addr) ^ node_addr;
        ++size_;
    }

    void erase(std::size_t pos) {
        if (pos >= size_) {
            throw std::out_of_range("XorLinkedList::erase: position out of range");
        }
        if (pos == 0) {
            pop_front();
            return;
        }
        if (pos + 1 == size_) {
            pop_back();
            return;
        }

        std::uintptr_t prev_addr = 0;
        Node* curr = head_;
        for (std::size_t i = 0; i < pos; ++i) {
            const std::uintptr_t curr_addr = to_addr(curr);
            curr = from_addr(prev_addr ^ curr->link);
            prev_addr = curr_addr;
        }

        Node* prev = from_addr(prev_addr);
        const std::uintptr_t curr_addr = to_addr(curr);
        const std::uintptr_t next_addr = prev_addr ^ curr->link;
        Node* next = from_addr(next_addr);
        prev->link = (prev->link ^ curr_addr) ^ next_addr;
        next->link = (next->link ^ curr_addr) ^ prev_addr;
        delete curr;
        --size_;
    }

    // Reverses the entire list in exact O(1) time by swapping endpoints (XOR links are symmetric).
    void reverse() noexcept { std::swap(head_, tail_); }

    void clear() noexcept {
        std::uintptr_t prev_addr = 0;
        Node* curr = head_;
        while (curr != nullptr) {
            const std::uintptr_t curr_addr = to_addr(curr);
            Node* next = from_addr(prev_addr ^ curr->link);
            delete curr;
            prev_addr = curr_addr;
            curr = next;
        }
        head_ = nullptr;
        tail_ = nullptr;
        size_ = 0;
    }

    [[nodiscard]] T& front() {
        if (head_ == nullptr) throw std::out_of_range("XorLinkedList::front: list is empty");
        return head_->value;
    }

    [[nodiscard]] const T& front() const {
        if (head_ == nullptr) throw std::out_of_range("XorLinkedList::front: list is empty");
        return head_->value;
    }

    [[nodiscard]] T& back() {
        if (tail_ == nullptr) throw std::out_of_range("XorLinkedList::back: list is empty");
        return tail_->value;
    }

    [[nodiscard]] const T& back() const {
        if (tail_ == nullptr) throw std::out_of_range("XorLinkedList::back: list is empty");
        return tail_->value;
    }

    [[nodiscard]] std::vector<T> to_vector() const {
        std::vector<T> out;
        out.reserve(size_);
        for (const T& v : *this) {
            out.push_back(v);
        }
        return out;
    }

    [[nodiscard]] iterator begin() noexcept { return iterator(head_, 0U, tail_); }
    [[nodiscard]] iterator end() noexcept { return iterator(nullptr, to_addr(tail_), tail_); }
    [[nodiscard]] const_iterator begin() const noexcept { return const_iterator(head_, 0U, tail_); }
    [[nodiscard]] const_iterator end() const noexcept {
        return const_iterator(nullptr, to_addr(tail_), tail_);
    }
    [[nodiscard]] const_iterator cbegin() const noexcept { return begin(); }
    [[nodiscard]] const_iterator cend() const noexcept { return end(); }

    [[nodiscard]] std::reverse_iterator<iterator> rbegin() noexcept {
        return std::reverse_iterator<iterator>(end());
    }
    [[nodiscard]] std::reverse_iterator<iterator> rend() noexcept {
        return std::reverse_iterator<iterator>(begin());
    }
    [[nodiscard]] std::reverse_iterator<const_iterator> rbegin() const noexcept {
        return std::reverse_iterator<const_iterator>(end());
    }
    [[nodiscard]] std::reverse_iterator<const_iterator> rend() const noexcept {
        return std::reverse_iterator<const_iterator>(begin());
    }

    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }

private:
    void push_front_node(Node* node) noexcept {
        const std::uintptr_t head_addr = to_addr(head_);
        node->link = head_addr;
        if (head_ != nullptr) {
            head_->link ^= to_addr(node);
        } else {
            tail_ = node;
        }
        head_ = node;
        ++size_;
    }

    void push_back_node(Node* node) noexcept {
        const std::uintptr_t tail_addr = to_addr(tail_);
        node->link = tail_addr;
        if (tail_ != nullptr) {
            tail_->link ^= to_addr(node);
        } else {
            head_ = node;
        }
        tail_ = node;
        ++size_;
    }

    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;
};

} // namespace ds::sequences
