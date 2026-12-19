#include "data_structures/range_queries/sparse_table/sparse_table.hpp"

#include <algorithm>
#include <cstddef>
#include <gtest/gtest.h>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace {

using ds::range_queries::SparseTable;

TEST(SparseTableTest, ExhaustiveRmqAcrossEverySubrange) {
    const std::vector<int> arr = {7, 2, 3, 0, 5, 10, 3, 12, 18};
    SparseTable<int> st(arr);

    EXPECT_EQ(st.size(), arr.size());
    for (std::size_t l = 0; l < arr.size(); ++l) {
        int expected = arr[l];
        for (std::size_t r = l; r < arr.size(); ++r) {
            expected = std::min(expected, arr[r]);
            EXPECT_EQ(st.query(l, r), expected);
        }
    }
}

struct MaxOp {
    int operator()(int a, int b) const noexcept { return std::max(a, b); }
};

struct GcdOp {
    int operator()(int a, int b) const noexcept { return std::gcd(a, b); }
};

TEST(SparseTableTest, CustomIdempotentOperationsMaxAndGcd) {
    const std::vector<int> arr = {12, 18, 24, 36, 15, 30};

    SparseTable<int, MaxOp> st_max(arr);
    EXPECT_EQ(st_max.query(0, 5), 36);
    EXPECT_EQ(st_max.query(4, 5), 30);

    SparseTable<int, GcdOp> st_gcd(arr);
    EXPECT_EQ(st_gcd.query(0, 3), 6);  // gcd(12,18,24,36) = 6
    EXPECT_EQ(st_gcd.query(2, 5), 3);  // gcd(24,36,15,30) = 3
    EXPECT_EQ(st_gcd.query(4, 5), 15); // gcd(15,30) = 15
}

TEST(SparseTableTest, SingleElementEmptyAndBoundsValidation) {
    SparseTable<int> single(std::vector<int>{42});
    EXPECT_EQ(single.query(0, 0), 42);

    SparseTable<int> empty;
    EXPECT_TRUE(empty.empty());
    EXPECT_THROW((void)empty.query(0, 0), std::out_of_range);

    EXPECT_THROW((void)single.query(1, 0), std::invalid_argument);
    EXPECT_THROW((void)single.query(0, 1), std::out_of_range);
}

} // namespace
