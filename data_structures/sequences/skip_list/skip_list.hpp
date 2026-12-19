#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <random>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace ds::sequences {

// Probabilistic Skip List with flat forward-pointer towers, iterative O(n) teardown
// (zero destructor stack overflow), zero-allocation search/lower_bound, and O(log n) expected ops.
template <typename T, typename Compare = std::less<T>>
class SkipList {
public:
    explicit SkipList(
        std::uint64_t seed = 0x9E3779B97F4A7C15ULL,
        double promotion_prob = 0.5,
        std::size_t max_level = 32,
        Compare comp = Compare{})
        : max_level_(max_level),
          prob_(promotion_prob),
          comp_(std::move(comp)),
          rng_(seed) {
        if (max_level == 0) {
            throw std::invalid_argument("SkipList: max_level must be >= 1");
        }
        if (!(promotion_prob > 0.0 && promotion_prob < 1.0)) {
            throw std::invalid_argument("SkipList: promotion_prob must be in (0, 1)");
        }
        head_ = std::make_unique<Node>(max_level);
    }

    SkipList(const SkipList& other)
        : max_level_(other.max_level_),
          prob_(other.prob_),
          comp_(other.comp_),
          rng_(other.rng_),
          head_(std::make_unique<Node>(other.max_level_)) {
        try {
            for (const T& v : other.to_vector()) {
                (void)insert(v);
            }
        } catch (...) {
            clear_nodes();
            throw;
        }
    }

    SkipList& operator=(const SkipList& other) {
        if (this != &other) {
            SkipList copy(other);
            swap(copy);
        }
        return *this;
    }

    SkipList(SkipList&& other) noexcept(std::is_nothrow_move_constructible_v<Compare>)
        : max_level_(other.max_level_),
          level_(other.level_),
          size_(other.size_),
          prob_(other.prob_),
          comp_(std::move(other.comp_)),
          rng_(other.rng_),
          head_(std::move(other.head_)) {
        other.level_ = 1;
        other.size_ = 0;
    }

    SkipList& operator=(SkipList&& other) noexcept(std::is_nothrow_move_assignable_v<Compare>) {
        if (this != &other) {
            clear_nodes();
            max_level_ = other.max_level_;
            level_ = other.level_;
            size_ = other.size_;
            prob_ = other.prob_;
            comp_ = std::move(other.comp_);
            rng_ = other.rng_;
            head_ = std::move(other.head_);
            other.level_ = 1;
            other.size_ = 0;
        }
        return *this;
    }

    ~SkipList() noexcept { clear_nodes(); }

    void swap(SkipList& other) noexcept(std::is_nothrow_swappable_v<Compare>) {
        using std::swap;
        swap(max_level_, other.max_level_);
        swap(level_, other.level_);
        swap(size_, other.size_);
        swap(prob_, other.prob_);
        swap(comp_, other.comp_);
        swap(rng_, other.rng_);
        swap(head_, other.head_);
    }

    bool insert(const T& value) {
        if (head_ == nullptr) {
            head_ = std::make_unique<Node>(max_level_);
            level_ = 1;
        }
        std::vector<Node*> update(max_level_, head_.get());
        Node* curr = head_.get();

        for (std::size_t lvl = level_; lvl-- > 0;) {
            while (curr->forward[lvl] != nullptr && comp_(*curr->forward[lvl]->value, value)) {
                curr = curr->forward[lvl];
            }
            update[lvl] = curr;
        }

        Node* next = curr->forward[0];
        if (next != nullptr && !comp_(value, *next->value)) {
            return false; // duplicate ignored
        }

        const std::size_t new_lvl = random_level();
        Node* node = new Node(value, new_lvl);
        if (new_lvl > level_) {
            level_ = new_lvl;
        }
        for (std::size_t i = 0; i < new_lvl; ++i) {
            node->forward[i] = update[i]->forward[i];
            update[i]->forward[i] = node;
        }
        ++size_;
        return true;
    }

    bool remove(const T& value) {
        if (head_ == nullptr || size_ == 0) {
            return false;
        }
        std::vector<Node*> update(level_, nullptr);
        Node* curr = head_.get();

        for (std::size_t lvl = level_; lvl-- > 0;) {
            while (curr->forward[lvl] != nullptr && comp_(*curr->forward[lvl]->value, value)) {
                curr = curr->forward[lvl];
            }
            update[lvl] = curr;
        }

        Node* target = curr->forward[0];
        if (target == nullptr || comp_(value, *target->value)) {
            return false;
        }

        for (std::size_t i = 0; i < level_; ++i) {
            if (update[i]->forward[i] != target) {
                break;
            }
            update[i]->forward[i] = target->forward[i];
        }
        delete target;
        while (level_ > 1 && head_->forward[level_ - 1] == nullptr) {
            --level_;
        }
        --size_;
        return true;
    }

    // Zero heap allocations in search/lookup paths.
    [[nodiscard]] bool contains(const T& value) const {
        const Node* cand = lower_bound_node(value);
        return cand != nullptr && !comp_(value, *cand->value);
    }

    [[nodiscard]] std::optional<T> lower_bound(const T& value) const {
        const Node* cand = lower_bound_node(value);
        return cand == nullptr ? std::nullopt : cand->value;
    }

    // Returns all stored elements v with lo <= v <= hi in sorted order.
    [[nodiscard]] std::vector<T> range_query(const T& lo, const T& hi) const {
        std::vector<T> out;
        if (comp_(hi, lo)) {
            return out;
        }
        const Node* curr = lower_bound_node(lo);
        while (curr != nullptr && !comp_(hi, *curr->value)) {
            out.push_back(*curr->value);
            curr = curr->forward[0];
        }
        return out;
    }

    [[nodiscard]] std::vector<T> to_vector() const {
        std::vector<T> out;
        out.reserve(size_);
        if (head_ == nullptr) {
            return out;
        }
        const Node* curr = head_->forward[0];
        while (curr != nullptr) {
            out.push_back(*curr->value);
            curr = curr->forward[0];
        }
        return out;
    }

    void clear() noexcept {
        clear_nodes();
        if (head_ != nullptr) {
            std::fill(head_->forward.begin(), head_->forward.end(), nullptr);
        }
        level_ = 1;
        size_ = 0;
    }

    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }
    [[nodiscard]] std::size_t height() const noexcept { return size_ == 0 ? 0U : level_; }

private:
    struct Node {
        std::optional<T> value;
        std::vector<Node*> forward;

        explicit Node(std::size_t lvl) : value(std::nullopt), forward(lvl, nullptr) {}
        Node(const T& v, std::size_t lvl) : value(v), forward(lvl, nullptr) {}
    };

    void clear_nodes() noexcept {
        if (head_ == nullptr) {
            return;
        }
        // Iterative teardown along level 0 prevents deep recursion stack overflow.
        Node* curr = head_->forward[0];
        while (curr != nullptr) {
            Node* next = curr->forward[0];
            delete curr;
            curr = next;
        }
        std::fill(head_->forward.begin(), head_->forward.end(), nullptr);
        level_ = 1;
        size_ = 0;
    }

    [[nodiscard]] const Node* lower_bound_node(const T& value) const {
        if (head_ == nullptr || size_ == 0) {
            return nullptr;
        }
        const Node* curr = head_.get();
        for (std::size_t lvl = level_; lvl-- > 0;) {
            while (curr->forward[lvl] != nullptr && comp_(*curr->forward[lvl]->value, value)) {
                curr = curr->forward[lvl];
            }
        }
        return curr->forward[0];
    }

    [[nodiscard]] std::size_t random_level() {
        std::size_t lvl = 1;
        std::uniform_real_distribution<double> dist(0.0, 1.0);
        while (lvl < max_level_ && dist(rng_) < prob_) {
            ++lvl;
        }
        return lvl;
    }

    std::size_t max_level_ = 32;
    std::size_t level_ = 1;
    std::size_t size_ = 0;
    double prob_ = 0.5;
    Compare comp_{};
    std::mt19937_64 rng_{0x9E3779B97F4A7C15ULL};
    std::unique_ptr<Node> head_;
};

} // namespace ds::sequences
