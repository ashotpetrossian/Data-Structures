#include "data_structures/sequences/mru_queue/mru_queue.hpp"

#include <cstddef>
#include <gtest/gtest.h>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using ds::sequences::MRUQueue;

TEST(MRUQueueTest, LeetCode1756ExampleAndPeek) {
    MRUQueue<int> q(8);
    EXPECT_EQ(q.fetch(3), 3);
    EXPECT_EQ(q.fetch(5), 6);
    EXPECT_EQ(q.fetch(2), 2);
    EXPECT_EQ(q.fetch(8), 2);
    EXPECT_EQ(q.peek(1), 1);
    EXPECT_EQ(q.peek(8), 2);
    EXPECT_EQ(q.to_vector(), (std::vector<int>{1, 4, 5, 7, 8, 3, 6, 2}));
}

TEST(MRUQueueTest, ExceedsOld2000FetchLimitViaCompactionMatchesVectorOracle) {
    // Regression: old implementation hardcoded n + 2000 and overflowed after 2000 fetches!
    MRUQueue<int> q(10);
    std::vector<int> oracle = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    std::mt19937 rng(555U);

    for (int step = 0; step < 5000; ++step) {
        const std::size_t k = 1U + static_cast<std::size_t>(rng() % oracle.size());
        const int got = q.fetch(k);
        const int expected = oracle[k - 1];
        oracle.erase(oracle.begin() + static_cast<std::ptrdiff_t>(k - 1));
        oracle.push_back(expected);
        ASSERT_EQ(got, expected);
    }
    EXPECT_EQ(q.to_vector(), oracle);
}

TEST(MRUQueueTest, GenericStringsAndBoundsValidation) {
    MRUQueue<std::string> sq(std::vector<std::string>{"a", "b", "c", "d"});
    EXPECT_EQ(sq.fetch(2), "b");
    EXPECT_EQ(sq.to_vector(), (std::vector<std::string>{"a", "c", "d", "b"}));

    // Regression: k == 0 must throw std::out_of_range (old code hung in an infinite loop!)
    EXPECT_THROW((void)sq.fetch(0), std::out_of_range);
    EXPECT_THROW((void)sq.fetch(5), std::out_of_range);
    EXPECT_THROW((void)sq.peek(0), std::out_of_range);

    MRUQueue<int> empty(0U);
    EXPECT_TRUE(empty.empty());
    EXPECT_THROW((void)empty.fetch(1), std::out_of_range);

    MRUQueue<std::string> empty_vec(std::vector<std::string>{});
    EXPECT_TRUE(empty_vec.empty());
    EXPECT_THROW((void)empty_vec.peek(1), std::out_of_range);

    // Single-element compaction stress + immediate peek()
    MRUQueue<int> single(1U);
    for (int i = 0; i < 40; ++i) {
        EXPECT_EQ(single.fetch(1), 1);
        EXPECT_EQ(single.peek(1), 1);
    }
    EXPECT_EQ(single.to_vector(), (std::vector<int>{1}));
}

} // namespace
