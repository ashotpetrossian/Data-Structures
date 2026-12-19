#include "data_structures/range_queries/segment_tree/segment_tree.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <numeric>
#include <random>
#include <stdexcept>
#include <vector>

namespace {

using ds::range_queries::LazySegmentTree;
using ds::range_queries::SegmentTree;

struct GcdOp {
    int operator()(int a, int b) const noexcept { return std::gcd(a, b); }
};

TEST(SegmentTreeTest, GenericMinAndGcdWithPointUpdates) {
    const std::vector<int> data = {5, 3, 7, 1, 4, 2, 8, 6};
    SegmentTree<int> st(data);
    EXPECT_EQ(st.query(0, 7), 1);
    EXPECT_EQ(st.query(0, 2), 3);
    EXPECT_EQ(st.query(4, 7), 2);

    st.update(3, 9); // replaces 1 with 9
    EXPECT_EQ(st.query(0, 7), 2);
    EXPECT_EQ(st.query(2, 4), 4);

    SegmentTree<int, GcdOp> gcd_st({12, 18, 24, 9});
    EXPECT_EQ(gcd_st.query(0, 2), 6);
    EXPECT_EQ(gcd_st.query(0, 3), 3);
    gcd_st.update(3, 30);
    EXPECT_EQ(gcd_st.query(0, 3), 6);
}

TEST(SegmentTreeTest, LazyPropagationRandomizedOracle) {
    std::vector<std::int64_t> arr = {2, 1, 5, 3, 4, 6, 2, 1};
    LazySegmentTree<std::int64_t> lst(arr);

    // Animated example: range_add(0, 3, +3), then query [2..5]
    lst.range_add(0, 3, 3);
    for (std::size_t i = 0; i <= 3; ++i) arr[i] += 3;
    EXPECT_EQ(lst.range_sum(2, 5), 8 + 6 + 4 + 6);
    EXPECT_EQ(lst.range_min(2, 5), 4);

    std::mt19937 rng(99U);
    for (int step = 0; step < 300; ++step) {
        const std::size_t a = static_cast<std::size_t>(rng() % arr.size());
        const std::size_t b = static_cast<std::size_t>(rng() % arr.size());
        const std::size_t l = std::min(a, b);
        const std::size_t r = std::max(a, b);

        if (rng() % 2 == 0) {
            const std::int64_t delta = static_cast<std::int64_t>(rng() % 41) - 20;
            lst.range_add(l, r, delta);
            for (std::size_t i = l; i <= r; ++i) arr[i] += delta;
        } else {
            std::int64_t exp_sum = 0;
            std::int64_t exp_min = arr[l];
            for (std::size_t i = l; i <= r; ++i) {
                exp_sum += arr[i];
                exp_min = std::min(exp_min, arr[i]);
            }
            EXPECT_EQ(lst.range_sum(l, r), exp_sum);
            EXPECT_EQ(lst.range_min(l, r), exp_min);
        }
    }
}

TEST(SegmentTreeTest, NonPowerOfTwoEmptyAndBoundsValidation) {
    // Non-power-of-two sizes: n = 1, 5, 7
    SegmentTree<int> single({42});
    EXPECT_EQ(single.query(0, 0), 42);
    single.update(0, -7);
    EXPECT_EQ(single.query(0, 0), -7);

    LazySegmentTree<std::int64_t> odd5(std::vector<std::int64_t>{5, 2, 8, 1, 9});
    odd5.range_add(0, 4, 0); // zero-delta no-op
    odd5.range_add(1, 3, 4); // [5, 6, 12, 5, 9]
    EXPECT_EQ(odd5.range_sum(0, 4), 37);
    EXPECT_EQ(odd5.range_min(1, 4), 5);

    LazySegmentTree<std::int64_t> odd7(std::vector<std::int64_t>{3, 7, 2, 9, 4, 6, 1});
    odd7.range_add(2, 6, -2); // [3, 7, 0, 7, 2, 4, -1]
    EXPECT_EQ(odd7.range_sum(0, 6), 22);
    EXPECT_EQ(odd7.range_min(0, 6), -1);

    SegmentTree<int> empty_st;
    EXPECT_TRUE(empty_st.empty());
    EXPECT_THROW((void)empty_st.query(0, 0), std::out_of_range);
    EXPECT_THROW(empty_st.update(0, 1), std::out_of_range);

    LazySegmentTree<std::int64_t> empty_lst;
    EXPECT_TRUE(empty_lst.empty());
    EXPECT_THROW(empty_lst.range_add(0, 0, 1), std::out_of_range);
    EXPECT_THROW((void)empty_lst.range_sum(0, 0), std::out_of_range);
    EXPECT_THROW((void)empty_lst.range_min(0, 0), std::out_of_range);

    LazySegmentTree<std::int64_t> lst(std::vector<std::int64_t>{10, 20});
    EXPECT_THROW(lst.range_add(1, 0, 5), std::invalid_argument);
    EXPECT_THROW((void)lst.range_sum(0, 2), std::out_of_range);
    EXPECT_THROW((void)lst.range_min(1, 0), std::invalid_argument);
}

} // namespace
