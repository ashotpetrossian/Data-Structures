#include "data_structures/trees/b_tree/b_tree.hpp"

#include <cstddef>
#include <gtest/gtest.h>
#include <random>
#include <set>
#include <stdexcept>
#include <vector>

namespace {

using ds::trees::BTree;

TEST(BTreeTest, SplitRootAndSearchBoundaryRegressions) {
    // Regression checks for old search() OOB (key > max) and splitChild() OOB write.
    BTree<int> bt(2);
    for (int v : {10, 20, 30, 40, 50, 60, 70, 80, 90}) {
        EXPECT_TRUE(bt.insert(v));
        EXPECT_TRUE(bt.verify_invariants());
    }
    EXPECT_FALSE(bt.insert(40)); // duplicate rejected
    EXPECT_FALSE(bt.contains(999)); // key > all keys (old OOB read!)
    EXPECT_FALSE(bt.contains(-5));
    EXPECT_TRUE(bt.contains(50));
    EXPECT_EQ(bt.inorder(), (std::vector<int>{10, 20, 30, 40, 50, 60, 70, 80, 90}));
    EXPECT_EQ(bt.height(), 3U);
}

TEST(BTreeTest, RandomizedInsertDeleteAcrossDegreesMatchesStdSetOracle) {
    for (std::size_t degree : {2U, 3U, 5U}) {
        BTree<int> bt(degree);
        std::set<int> oracle;
        std::mt19937 rng(static_cast<unsigned>(100U + degree));

        for (int step = 0; step < 1200; ++step) {
            const int key = static_cast<int>(rng() % 200);
            if (rng() % 2 == 0) {
                EXPECT_EQ(bt.insert(key), oracle.insert(key).second);
            } else {
                EXPECT_EQ(bt.remove(key), oracle.erase(key) > 0);
            }
            ASSERT_TRUE(bt.verify_invariants());
            ASSERT_EQ(bt.size(), oracle.size());
        }

        const std::vector<int> expected(oracle.begin(), oracle.end());
        EXPECT_EQ(bt.inorder(), expected);
        // Drain completely to exercise root shrinking and merges down to empty
        for (int k : expected) {
            EXPECT_TRUE(bt.remove(k));
            ASSERT_TRUE(bt.verify_invariants());
        }
        EXPECT_TRUE(bt.empty());
        EXPECT_EQ(bt.height(), 0U);
    }
}

TEST(BTreeTest, DeepCopyMoveAndInvalidDegreeValidation) {
    EXPECT_THROW(BTree<int>(0), std::invalid_argument);
    EXPECT_THROW(BTree<int>(1), std::invalid_argument);

    BTree<int> a(2);
    for (int v : {10, 20, 5, 6, 12, 30, 7, 17}) a.insert(v);

    BTree<int> b(a); // deep copy (no shared_ptr aliasing!)
    EXPECT_TRUE(b.remove(12));
    EXPECT_TRUE(a.contains(12));
    EXPECT_FALSE(b.contains(12));
    EXPECT_TRUE(a.verify_invariants());
    EXPECT_TRUE(b.verify_invariants());

    BTree<int> c(std::move(a));
    EXPECT_TRUE(a.empty());
    EXPECT_TRUE(a.insert(99));
    EXPECT_TRUE(a.verify_invariants());
    EXPECT_EQ(c.size(), 8U);
}

} // namespace
