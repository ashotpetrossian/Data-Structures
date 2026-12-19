#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

namespace ds::range_queries {

// Fenwick Tree (Binary Indexed Tree) with O(n) build, O(log n) point updates,
// O(log n) prefix/range sums, and O(log n) binary-lifting lower_bound.
// Exposes a clean 0-based public API while maintaining a 1-based internal BIT array.
template <typename T = std::int64_t>
class FenwickTree {
public:
    explicit FenwickTree(std::size_t n = 0) : n_(n) {
        if (n == std::numeric_limits<std::size_t>::max()) {
            throw std::length_error("FenwickTree: size overflow");
        }
        tree_.assign(n + 1, T{});
    }

    explicit FenwickTree(const std::vector<T>& values) : n_(values.size()), tree_(values.size() + 1, T{}) {
        // O(n) linear-time construction via direct parent propagation.
        for (std::size_t i = 1; i <= n_; ++i) {
            tree_[i] += values[i - 1];
            const std::size_t parent = i + lsb(i);
            if (parent <= n_) {
                tree_[parent] += tree_[i];
            }
        }
    }

    [[nodiscard]] std::size_t size() const noexcept { return n_; }
    [[nodiscard]] bool empty() const noexcept { return n_ == 0; }

    void add(std::size_t index, T delta) {
        check_index(index);
        for (std::size_t i = index + 1; i <= n_; i += lsb(i)) {
            tree_[i] += delta;
        }
    }

    [[nodiscard]] T prefix_sum(std::size_t index) const {
        check_index(index);
        T sum{};
        for (std::size_t i = index + 1; i > 0; i -= lsb(i)) {
            sum += tree_[i];
        }
        return sum;
    }

    [[nodiscard]] T range_sum(std::size_t left, std::size_t right) const {
        if (left > right) {
            throw std::invalid_argument("FenwickTree::range_sum: left must be <= right");
        }
        check_index(right);
        return left == 0 ? prefix_sum(right) : prefix_sum(right) - prefix_sum(left - 1);
    }

    [[nodiscard]] T get(std::size_t index) const { return range_sum(index, index); }

    void set(std::size_t index, T value) {
        const T current = get(index);
        add(index, value - current);
    }

    // O(log n) BIT binary lifting: returns smallest 0-based index i with prefix_sum(i) >= target
    // (assuming all stored element values are non-negative), or size() if total sum < target.
    [[nodiscard]] std::size_t lower_bound(T target) const {
        if (n_ == 0 || target <= T{}) {
            return 0;
        }
        std::size_t pos = 0;
        T acc{};
        for (std::size_t step = std::bit_floor(n_); step > 0; step >>= 1) {
            if (pos + step <= n_ && acc + tree_[pos + step] < target) {
                pos += step;
                acc += tree_[pos];
            }
        }
        return pos;
    }

private:
    [[nodiscard]] static constexpr std::size_t lsb(std::size_t i) noexcept {
        return i & (~i + std::size_t{1});
    }

    void check_index(std::size_t index) const {
        if (index >= n_) {
            throw std::out_of_range("FenwickTree: index out of range");
        }
    }

    std::size_t n_ = 0;
    std::vector<T> tree_;
};

} // namespace ds::range_queries
