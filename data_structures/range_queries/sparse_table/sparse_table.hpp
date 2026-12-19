#pragma once

#include <bit>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ds::range_queries {

template <typename T>
struct MinCombine {
    constexpr const T& operator()(const T& a, const T& b) const {
        return b < a ? b : a;
    }
};

// Static Sparse Table answering arbitrary idempotent range queries (min, max, gcd, bitwise AND/OR)
// in O(1) time after O(n log n) preprocessing, using exact integer bit_width indexing.
template <typename T, typename Op = MinCombine<T>>
class SparseTable {
public:
    SparseTable() = default;

    explicit SparseTable(const std::vector<T>& values, Op op = Op{})
        : n_(values.size()), op_(std::move(op)) {
        if (n_ == 0) {
            return;
        }
        const std::size_t max_k = std::bit_width(n_);
        table_.resize(max_k);
        table_[0] = values;

        for (std::size_t j = 1; j < max_k; ++j) {
            const std::size_t len = std::size_t{1} << j;
            const std::size_t half = len >> 1;
            const std::size_t count = n_ - len + 1;
            table_[j].reserve(count);
            for (std::size_t i = 0; i < count; ++i) {
                table_[j].push_back(op_(table_[j - 1][i], table_[j - 1][i + half]));
            }
        }
    }

    [[nodiscard]] std::size_t size() const noexcept { return n_; }
    [[nodiscard]] bool empty() const noexcept { return n_ == 0; }

    // Answers op(values[left], ..., values[right]) in O(1) time (requires idempotent Op).
    [[nodiscard]] T query(std::size_t left, std::size_t right) const {
        if (left > right) {
            throw std::invalid_argument("SparseTable::query: left must be <= right");
        }
        if (right >= n_) {
            throw std::out_of_range("SparseTable::query: index out of range");
        }
        const std::size_t len = right - left + 1;
        const std::size_t k = std::bit_width(len) - 1;
        const std::size_t span = std::size_t{1} << k;
        return op_(table_[k][left], table_[k][right + 1 - span]);
    }

private:
    std::size_t n_ = 0;
    Op op_{};
    std::vector<std::vector<T>> table_;
};

} // namespace ds::range_queries
