#pragma once

#include "data_structures/range_queries/fenwick_tree/fenwick_tree.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace ds::sequences {

// Most-Recently-Used (MRU) Queue backed by FenwickTree + O(log n) BIT binary lifting and
// automatic tombstone compaction (supports unlimited fetch() calls with zero fixed-buffer cap).
// Time: O(log n) amortized per fetch(k) and O(log n) worst-case per peek(k); Space: O(n).
template <typename T = int>
class MRUQueue {
public:
    // Constructs the classic 1..n queue [1, 2, ..., n] (available for non-bool arithmetic types).
    explicit MRUQueue(std::size_t n) requires (std::is_arithmetic_v<T> && !std::is_same_v<T, bool>) {
        std::vector<T> init;
        init.reserve(n);
        for (std::size_t i = 1; i <= n; ++i) {
            init.push_back(static_cast<T>(i));
        }
        initialize(std::move(init));
    }

    explicit MRUQueue(std::vector<T> items) { initialize(std::move(items)); }

    // 1-based fetch(k): moves the k-th element (1 <= k <= size()) to the back and returns it.
    [[nodiscard]] T fetch(std::size_t k) {
        validate_k(k, "MRUQueue::fetch");
        if (tail_ == slots_.size()) {
            compact();
        }
        const std::size_t pos = bit_.lower_bound(static_cast<std::int64_t>(k));
        // Strong exception safety: copy into tail slot BEFORE mutating old slot or BIT.
        slots_[tail_].emplace(*slots_[pos]);
        T value = std::move(*slots_[pos]);
        slots_[pos].reset();
        bit_.add(pos, -1);
        bit_.add(tail_, 1);
        ++tail_;
        return value;
    }

    // 1-based non-mutating peek(k): returns the k-th element in O(log n) without moving it.
    [[nodiscard]] const T& peek(std::size_t k) const {
        validate_k(k, "MRUQueue::peek");
        const std::size_t pos = bit_.lower_bound(static_cast<std::int64_t>(k));
        return *slots_[pos];
    }

    [[nodiscard]] std::vector<T> to_vector() const {
        std::vector<T> out;
        out.reserve(active_size_);
        for (std::size_t i = 0; i < tail_; ++i) {
            if (slots_[i].has_value()) {
                out.push_back(*slots_[i]);
            }
        }
        return out;
    }

    [[nodiscard]] std::size_t size() const noexcept { return active_size_; }
    [[nodiscard]] bool empty() const noexcept { return active_size_ == 0; }

private:
    void validate_k(std::size_t k, const char* caller) const {
        if (k == 0 || k > active_size_) {
            throw std::out_of_range(std::string(caller) + ": 1-based index k out of range");
        }
    }

    void initialize(std::vector<T> items) {
        const std::size_t n = items.size();
        const std::size_t cap = std::max<std::size_t>(n * 2, 8U);
        std::vector<std::optional<T>> new_slots(cap);
        std::vector<std::int64_t> occupancy(cap, 0);
        for (std::size_t i = 0; i < n; ++i) {
            new_slots[i].emplace(std::move(items[i]));
            occupancy[i] = 1;
        }
        ds::range_queries::FenwickTree<std::int64_t> new_bit(occupancy);
        slots_ = std::move(new_slots);
        bit_ = std::move(new_bit);
        active_size_ = n;
        tail_ = n;
    }

    // Packs active elements back into [0..active_size_-1] in O(n) -> O(1) amortized per fetch.
    void compact() {
        std::vector<T> packed;
        packed.reserve(active_size_);
        for (std::size_t i = 0; i < tail_; ++i) {
            if (slots_[i].has_value()) {
                packed.push_back(std::move(*slots_[i]));
            }
        }
        initialize(std::move(packed));
    }

    std::size_t active_size_ = 0;
    std::size_t tail_ = 0;
    std::vector<std::optional<T>> slots_;
    ds::range_queries::FenwickTree<std::int64_t> bit_{0};
};

} // namespace ds::sequences
