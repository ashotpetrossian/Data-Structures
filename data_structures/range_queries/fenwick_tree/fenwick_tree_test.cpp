#include "data_structures/range_queries/fenwick_tree/fenwick_tree.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <numeric>
#include <random>
#include <stdexcept>
#include <vector>

namespace {

using ds::range_queries::FenwickTree;

TEST(FenwickTreeTest, LinearBuildUpdatesRangeSumsAndBinaryLifting) {
    const std::vector<std::int64_t> data = {3, 2, -1, 6, 5, 4, -3, 3};
    FenwickTree<std::int64_t> bit(data);

    EXPECT_EQ(bit.size(), data.size());
    EXPECT_EQ(bit.prefix_sum(0), 3);
    EXPECT_EQ(bit.prefix_sum(7), 19);
    EXPECT_EQ(bit.range_sum(2, 5), 14); // -1 + 6 + 5 + 4

    bit.add(2, 5); // data[2] becomes 4
    EXPECT_EQ(bit.get(2), 4);
    EXPECT_EQ(bit.range_sum(2, 5), 19);

    bit.set(0, 10);
    EXPECT_EQ(bit.get(0), 10);
    EXPECT_EQ(bit.prefix_sum(1), 12);

    // Binary lifting on non-negative weights: [1, 0, 2, 1, 3] -> prefixes [1, 1, 3, 4, 7]
    FenwickTree<std::int64_t> freq(std::vector<std::int64_t>{1, 0, 2, 1, 3});
    EXPECT_EQ(freq.lower_bound(0), 0U);
    EXPECT_EQ(freq.lower_bound(1), 0U);
    EXPECT_EQ(freq.lower_bound(2), 2U);
    EXPECT_EQ(freq.lower_bound(3), 2U);
    EXPECT_EQ(freq.lower_bound(4), 3U);
    EXPECT_EQ(freq.lower_bound(7), 4U);
    EXPECT_EQ(freq.lower_bound(8), 5U); // beyond total sum -> size()
}

TEST(FenwickTreeTest, RandomizedUpdatesAnd64BitSumsMatchOracle) {
    std::vector<std::int64_t> arr(64, 1'000'000'000LL);
    FenwickTree<std::int64_t> bit(arr);
    EXPECT_EQ(bit.range_sum(0, 63), 64'000'000'000LL); // exceeds INT32_MAX

    std::mt19937 rng(77U);
    for (int step = 0; step < 300; ++step) {
        const std::size_t idx = static_cast<std::size_t>(rng() % arr.size());
        const std::int64_t delta = static_cast<std::int64_t>(rng() % 2001) - 1000;
        arr[idx] += delta;
        bit.add(idx, delta);

        const std::size_t a = static_cast<std::size_t>(rng() % arr.size());
        const std::size_t b = static_cast<std::size_t>(rng() % arr.size());
        const std::size_t l = std::min(a, b);
        const std::size_t r = std::max(a, b);
        const std::int64_t expected = std::accumulate(
            arr.begin() + static_cast<std::ptrdiff_t>(l),
            arr.begin() + static_cast<std::ptrdiff_t>(r + 1),
            std::int64_t{0});
        EXPECT_EQ(bit.range_sum(l, r), expected);
    }
}

TEST(FenwickTreeTest, EmptyAndBoundsValidation) {
    FenwickTree<std::int64_t> empty(0);
    EXPECT_TRUE(empty.empty());
    EXPECT_EQ(empty.lower_bound(1), 0U);
    EXPECT_THROW((void)empty.prefix_sum(0), std::out_of_range);

    FenwickTree<std::int64_t> bit(std::vector<std::int64_t>{1, 2, 3});
    EXPECT_THROW(bit.add(3, 1), std::out_of_range);
    EXPECT_THROW((void)bit.prefix_sum(3), std::out_of_range);
    EXPECT_THROW((void)bit.range_sum(2, 1), std::invalid_argument);
    EXPECT_THROW((void)bit.range_sum(0, 3), std::out_of_range);
}

} // namespace
