#pragma once

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ds::disjoint_set {

// Disjoint Set Union (Union-Find) with union by size and iterative path compression.
// Time: O(alpha(n)) amortized per find / unite / connected; Space: O(n).
class UnionFind {
public:
    explicit UnionFind(std::size_t n = 0)
        : parent_(n), comp_size_(n, 1U), num_components_(n) {
        std::iota(parent_.begin(), parent_.end(), std::size_t{0});
    }

    // Iterative find with full path compression (honestly non-const: mutates parent_).
    [[nodiscard]] std::size_t find(std::size_t x) {
        check_index(x);
        std::size_t root = x;
        while (parent_[root] != root) {
            root = parent_[root];
        }
        while (parent_[x] != root) {
            const std::size_t next = parent_[x];
            parent_[x] = root;
            x = next;
        }
        return root;
    }

    // Pure read-only find without path compression (safe on shared const UnionFind&).
    [[nodiscard]] std::size_t find_const(std::size_t x) const {
        check_index(x);
        while (parent_[x] != x) {
            x = parent_[x];
        }
        return x;
    }

    // Unites the sets containing p and q by size; returns true if they were previously disjoint.
    bool unite(std::size_t p, std::size_t q) {
        std::size_t r1 = find(p);
        std::size_t r2 = find(q);
        if (r1 == r2) {
            return false;
        }
        if (comp_size_[r1] < comp_size_[r2]) {
            std::swap(r1, r2);
        }
        parent_[r2] = r1;
        comp_size_[r1] += comp_size_[r2];
        --num_components_;
        return true;
    }

    [[nodiscard]] bool connected(std::size_t p, std::size_t q) { return find(p) == find(q); }

    [[nodiscard]] std::size_t component_size(std::size_t p) { return comp_size_[find(p)]; }

    [[nodiscard]] std::size_t add_element() {
        const std::size_t id = parent_.size();
        parent_.reserve(id + 1);
        comp_size_.reserve(id + 1);
        parent_.push_back(id);
        comp_size_.push_back(1U);
        ++num_components_;
        return id;
    }

    void reset() noexcept {
        std::iota(parent_.begin(), parent_.end(), std::size_t{0});
        std::fill(comp_size_.begin(), comp_size_.end(), std::size_t{1});
        num_components_ = parent_.size();
    }

    [[nodiscard]] std::vector<std::vector<std::size_t>> components() {
        std::vector<std::vector<std::size_t>> buckets(parent_.size());
        for (std::size_t i = 0; i < parent_.size(); ++i) {
            buckets[find(i)].push_back(i);
        }
        std::vector<std::vector<std::size_t>> groups;
        groups.reserve(num_components_);
        for (auto& b : buckets) {
            if (!b.empty()) {
                groups.push_back(std::move(b));
            }
        }
        return groups;
    }

    [[nodiscard]] std::size_t size() const noexcept { return parent_.size(); }
    [[nodiscard]] bool empty() const noexcept { return parent_.empty(); }
    [[nodiscard]] std::size_t num_components() const noexcept { return num_components_; }

private:
    void check_index(std::size_t x) const {
        if (x >= parent_.size()) {
            throw std::out_of_range("UnionFind: element index out of range");
        }
    }

    std::vector<std::size_t> parent_;
    std::vector<std::size_t> comp_size_;
    std::size_t num_components_ = 0;
};

} // namespace ds::disjoint_set
