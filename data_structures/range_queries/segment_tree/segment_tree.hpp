#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace ds::range_queries {

template <typename T>
struct SegmentMin {
    constexpr const T& operator()(const T& a, const T& b) const {
        return b < a ? b : a;
    }
};

// Generic bottom-up / recursive Segment Tree supporting any associative monoid (min, max, sum,
// gcd, xor) with O(n) auto-build, O(log n) point updates, and O(log n) range queries.
template <typename T, typename Combine = SegmentMin<T>>
class SegmentTree {
public:
    SegmentTree() = default;

    explicit SegmentTree(const std::vector<T>& values, Combine combine = Combine{})
        : n_(values.size()), combine_(std::move(combine)), tree_(values.empty() ? 0U : 4U * values.size()) {
        if (n_ > 0) {
            build(values, 1, 0, n_ - 1);
        }
    }

    [[nodiscard]] std::size_t size() const noexcept { return n_; }
    [[nodiscard]] bool empty() const noexcept { return n_ == 0; }

    void update(std::size_t index, const T& value) {
        if (index >= n_) {
            throw std::out_of_range("SegmentTree::update: index out of range");
        }
        update_node(1, 0, n_ - 1, index, value);
    }

    [[nodiscard]] T query(std::size_t left, std::size_t right) const {
        if (left > right) {
            throw std::invalid_argument("SegmentTree::query: left must be <= right");
        }
        if (right >= n_) {
            throw std::out_of_range("SegmentTree::query: index out of range");
        }
        return query_node(1, 0, n_ - 1, left, right);
    }

private:
    void build(const std::vector<T>& values, std::size_t node, std::size_t l, std::size_t r) {
        if (l == r) {
            tree_[node] = values[l];
            return;
        }
        const std::size_t mid = l + (r - l) / 2;
        build(values, 2 * node, l, mid);
        build(values, 2 * node + 1, mid + 1, r);
        tree_[node] = combine_(tree_[2 * node], tree_[2 * node + 1]);
    }

    void update_node(
        std::size_t node, std::size_t l, std::size_t r, std::size_t idx, const T& value) {
        if (l == r) {
            tree_[node] = value;
            return;
        }
        const std::size_t mid = l + (r - l) / 2;
        if (idx <= mid) {
            update_node(2 * node, l, mid, idx, value);
        } else {
            update_node(2 * node + 1, mid + 1, r, idx, value);
        }
        tree_[node] = combine_(tree_[2 * node], tree_[2 * node + 1]);
    }

    [[nodiscard]] T query_node(
        std::size_t node, std::size_t l, std::size_t r, std::size_t ql, std::size_t qr) const {
        if (ql <= l && r <= qr) {
            return tree_[node];
        }
        const std::size_t mid = l + (r - l) / 2;
        if (qr <= mid) {
            return query_node(2 * node, l, mid, ql, qr);
        }
        if (ql > mid) {
            return query_node(2 * node + 1, mid + 1, r, ql, qr);
        }
        return combine_(
            query_node(2 * node, l, mid, ql, qr),
            query_node(2 * node + 1, mid + 1, r, ql, qr));
    }

    std::size_t n_ = 0;
    Combine combine_{};
    std::vector<T> tree_;
};

// Segment Tree with Lazy Propagation supporting O(log n) range_add, range_sum, and range_min.
// Queries carry pending lazy tags down without mutating the tree (100% const-safe).
template <typename T = std::int64_t>
class LazySegmentTree {
public:
    LazySegmentTree() = default;

    explicit LazySegmentTree(const std::vector<T>& values)
        : n_(values.size()),
          sum_(values.empty() ? 0U : 4U * values.size(), T{}),
          min_(values.empty() ? 0U : 4U * values.size(), T{}),
          lazy_(values.empty() ? 0U : 4U * values.size(), T{}) {
        if (n_ > 0) {
            build(values, 1, 0, n_ - 1);
        }
    }

    [[nodiscard]] std::size_t size() const noexcept { return n_; }
    [[nodiscard]] bool empty() const noexcept { return n_ == 0; }

    void range_add(std::size_t left, std::size_t right, T delta) {
        validate_range(left, right, "LazySegmentTree::range_add");
        if (delta == T{}) {
            return;
        }
        update_range(1, 0, n_ - 1, left, right, delta);
    }

    [[nodiscard]] T range_sum(std::size_t left, std::size_t right) const {
        validate_range(left, right, "LazySegmentTree::range_sum");
        return query_sum(1, 0, n_ - 1, left, right, T{});
    }

    [[nodiscard]] T range_min(std::size_t left, std::size_t right) const {
        validate_range(left, right, "LazySegmentTree::range_min");
        return query_min(1, 0, n_ - 1, left, right, T{});
    }

private:
    void validate_range(std::size_t left, std::size_t right, const char* caller) const {
        if (left > right) {
            throw std::invalid_argument(std::string(caller) + ": left must be <= right");
        }
        if (right >= n_) {
            throw std::out_of_range(std::string(caller) + ": index out of range");
        }
    }

    void build(const std::vector<T>& values, std::size_t node, std::size_t l, std::size_t r) {
        if (l == r) {
            sum_[node] = values[l];
            min_[node] = values[l];
            return;
        }
        const std::size_t mid = l + (r - l) / 2;
        build(values, 2 * node, l, mid);
        build(values, 2 * node + 1, mid + 1, r);
        sum_[node] = sum_[2 * node] + sum_[2 * node + 1];
        min_[node] = std::min(min_[2 * node], min_[2 * node + 1]);
    }

    void apply(std::size_t node, std::size_t l, std::size_t r, T delta) {
        sum_[node] += delta * static_cast<T>(r - l + 1);
        min_[node] += delta;
        lazy_[node] += delta;
    }

    void push(std::size_t node, std::size_t l, std::size_t r) {
        if (lazy_[node] != T{}) {
            const std::size_t mid = l + (r - l) / 2;
            apply(2 * node, l, mid, lazy_[node]);
            apply(2 * node + 1, mid + 1, r, lazy_[node]);
            lazy_[node] = T{};
        }
    }

    void update_range(
        std::size_t node, std::size_t l, std::size_t r,
        std::size_t ql, std::size_t qr, T delta) {
        if (ql <= l && r <= qr) {
            apply(node, l, r, delta);
            return;
        }
        push(node, l, r);
        const std::size_t mid = l + (r - l) / 2;
        if (ql <= mid) {
            update_range(2 * node, l, mid, ql, qr, delta);
        }
        if (qr > mid) {
            update_range(2 * node + 1, mid + 1, r, ql, qr, delta);
        }
        sum_[node] = sum_[2 * node] + sum_[2 * node + 1];
        min_[node] = std::min(min_[2 * node], min_[2 * node + 1]);
    }

    [[nodiscard]] T query_sum(
        std::size_t node, std::size_t l, std::size_t r,
        std::size_t ql, std::size_t qr, T carried) const {
        if (ql <= l && r <= qr) {
            return sum_[node] + carried * static_cast<T>(r - l + 1);
        }
        const T next_carried = carried + lazy_[node];
        const std::size_t mid = l + (r - l) / 2;
        T total{};
        if (ql <= mid) {
            total += query_sum(2 * node, l, mid, ql, qr, next_carried);
        }
        if (qr > mid) {
            total += query_sum(2 * node + 1, mid + 1, r, ql, qr, next_carried);
        }
        return total;
    }

    [[nodiscard]] T query_min(
        std::size_t node, std::size_t l, std::size_t r,
        std::size_t ql, std::size_t qr, T carried) const {
        if (ql <= l && r <= qr) {
            return min_[node] + carried;
        }
        const T next_carried = carried + lazy_[node];
        const std::size_t mid = l + (r - l) / 2;
        if (qr <= mid) {
            return query_min(2 * node, l, mid, ql, qr, next_carried);
        }
        if (ql > mid) {
            return query_min(2 * node + 1, mid + 1, r, ql, qr, next_carried);
        }
        return std::min(
            query_min(2 * node, l, mid, ql, qr, next_carried),
            query_min(2 * node + 1, mid + 1, r, ql, qr, next_carried));
    }

    std::size_t n_ = 0;
    std::vector<T> sum_;
    std::vector<T> min_;
    std::vector<T> lazy_;
};

} // namespace ds::range_queries
