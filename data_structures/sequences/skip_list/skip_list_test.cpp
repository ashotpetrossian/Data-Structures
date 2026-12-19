#include "data_structures/sequences/skip_list/skip_list.hpp"

#include <gtest/gtest.h>
#include <limits>
#include <optional>
#include <random>
#include <set>
#include <stdexcept>
#include <vector>

namespace {

using ds::sequences::SkipList;

TEST(SkipListTest, InsertSearchLowerBoundRangeQueryAndRemove) {
    SkipList<int> sl(12345U);
    for (int v : {3, 6, 7, 9, 12, 19, 17, 26, 21, 25}) {
        EXPECT_TRUE(sl.insert(v));
    }
    EXPECT_FALSE(sl.insert(19)); // duplicate ignored
    EXPECT_EQ(sl.size(), 10U);
    EXPECT_TRUE(sl.contains(19));
    EXPECT_FALSE(sl.contains(18));
    EXPECT_EQ(sl.lower_bound(18), 19);
    EXPECT_EQ(sl.lower_bound(19), 19);
    EXPECT_EQ(sl.lower_bound(100), std::nullopt);
    EXPECT_EQ(sl.range_query(9, 21), (std::vector<int>{9, 12, 17, 19, 21}));
    EXPECT_TRUE(sl.range_query(25, 10).empty());

    EXPECT_TRUE(sl.remove(19));
    EXPECT_FALSE(sl.contains(19));
    EXPECT_FALSE(sl.remove(19));
    EXPECT_EQ(sl.size(), 9U);
}

TEST(SkipListTest, RandomizedOracleLargeIterativeTeardownAndRuleOfFive) {
    SkipList<int> sl(2026U);
    std::set<int> oracle;
    std::mt19937 rng(2026U);

    for (int step = 0; step < 1500; ++step) {
        const int key = static_cast<int>(rng() % 300);
        if (rng() % 2 == 0) {
            EXPECT_EQ(sl.insert(key), oracle.insert(key).second);
        } else {
            EXPECT_EQ(sl.remove(key), oracle.erase(key) > 0);
        }
        ASSERT_EQ(sl.size(), oracle.size());
    }
    const std::vector<int> expected(oracle.begin(), oracle.end());
    EXPECT_EQ(sl.to_vector(), expected);

    // Deep copy and move semantics
    SkipList<int> copy(sl);
    EXPECT_EQ(copy.to_vector(), expected);
    if (!expected.empty()) {
        EXPECT_TRUE(copy.remove(expected.front()));
        EXPECT_TRUE(sl.contains(expected.front()));
    }
    SkipList<int> moved(std::move(sl));
    EXPECT_TRUE(sl.empty());
    EXPECT_TRUE(sl.insert(777));
    EXPECT_TRUE(sl.contains(777));
    EXPECT_EQ(moved.size(), expected.size());

    // Parameter validation (including NaN probability)
    EXPECT_THROW(SkipList<int>(1, 0.5, 0), std::invalid_argument);
    EXPECT_THROW(SkipList<int>(1, 0.0, 16), std::invalid_argument);
    EXPECT_THROW(SkipList<int>(1, 1.0, 16), std::invalid_argument);
    EXPECT_THROW(SkipList<int>(1, std::numeric_limits<double>::quiet_NaN(), 16), std::invalid_argument);

    // Empty operations, max_level == 1, and clear()
    SkipList<int> flat(7U, 0.5, 1);
    EXPECT_FALSE(flat.contains(1));
    EXPECT_FALSE(flat.remove(1));
    EXPECT_EQ(flat.lower_bound(1), std::nullopt);
    EXPECT_TRUE(flat.range_query(0, 10).empty());
    for (int v : {5, 1, 3, 2, 4}) EXPECT_TRUE(flat.insert(v));
    EXPECT_EQ(flat.to_vector(), (std::vector<int>{1, 2, 3, 4, 5}));
    flat.clear();
    EXPECT_TRUE(flat.empty());
    EXPECT_TRUE(flat.insert(99));
    EXPECT_EQ(flat.to_vector(), (std::vector<int>{99}));
}

TEST(SkipListTest, FiveThousandDistinctNodesIterativeTeardown) {
    SkipList<int> large(999U);
    for (int i = 0; i < 5000; ++i) {
        EXPECT_TRUE(large.insert(i));
    }
    EXPECT_EQ(large.size(), 5000U);
    EXPECT_EQ(large.lower_bound(2500), 2500);
    EXPECT_EQ(large.range_query(4997, 5005), (std::vector<int>{4997, 4998, 4999}));
}

} // namespace
