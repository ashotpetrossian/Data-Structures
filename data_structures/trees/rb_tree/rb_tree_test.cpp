#include "data_structures/trees/rb_tree/rb_tree.hpp"

#include <gtest/gtest.h>
#include <random>
#include <set>
#include <stdexcept>
#include <vector>

namespace {

using ds::trees::RBTree;

TEST(RBTreeTest, RemoveNonExistentAndAllDeleteBranchesPreserveInvariants) {
    RBTree<int> tree;
    // Regression: deleting a missing key must return false without corrupting the tree.
    EXPECT_FALSE(tree.remove(99));
    for (int v : {10, 20, 30, 15, 25, 5, 1, 8}) {
        EXPECT_TRUE(tree.insert(v));
        EXPECT_TRUE(tree.verify_invariants());
    }
    EXPECT_FALSE(tree.insert(20)); // duplicate rejected
    EXPECT_FALSE(tree.remove(999)); // missing key on non-empty tree
    EXPECT_TRUE(tree.verify_invariants());

    // Delete 0-child, 1-child (left-only and right-only), and 2-child black/red nodes
    for (int v : {1, 5, 20, 10, 8, 25, 15, 30}) {
        EXPECT_TRUE(tree.remove(v));
        EXPECT_TRUE(tree.verify_invariants());
    }
    EXPECT_TRUE(tree.empty());
}

TEST(RBTreeTest, StressRandomized2000OpsMatchesStdSetOracle) {
    RBTree<int> tree;
    std::set<int> oracle;
    std::mt19937 rng(1337U);

    for (int step = 0; step < 2000; ++step) {
        const int key = static_cast<int>(rng() % 250);
        if (rng() % 2 == 0) {
            EXPECT_EQ(tree.insert(key), oracle.insert(key).second);
        } else {
            EXPECT_EQ(tree.remove(key), oracle.erase(key) > 0);
        }
        ASSERT_TRUE(tree.verify_invariants());
        ASSERT_EQ(tree.size(), oracle.size());
    }

    const std::vector<int> expected(oracle.begin(), oracle.end());
    EXPECT_EQ(tree.inorder(), expected);
    if (!oracle.empty()) {
        EXPECT_EQ(tree.min(), *oracle.begin());
        EXPECT_EQ(tree.max(), *oracle.rbegin());
    }
}

TEST(RBTreeTest, DeepCopyMoveNonDefaultConstructibleAndEmptyChecks) {
    struct Key {
        int id;
        explicit Key(int v) : id(v) {} // intentionally NOT default-constructible!
        bool operator<(const Key& o) const noexcept { return id < o.id; }
    };

    RBTree<Key> ktree;
    for (int v : {5, 2, 8, 1, 3, 7, 9}) {
        EXPECT_TRUE(ktree.insert(Key(v)));
    }
    EXPECT_TRUE(ktree.verify_invariants());
    EXPECT_EQ(ktree.min().id, 1);
    EXPECT_EQ(ktree.max().id, 9);

    RBTree<int> a;
    for (int v : {4, 2, 6, 1, 3, 5, 7}) a.insert(v);
    RBTree<int> b(a); // deep copy
    EXPECT_TRUE(b.remove(4));
    EXPECT_TRUE(a.contains(4));
    EXPECT_FALSE(b.contains(4));
    EXPECT_TRUE(a.verify_invariants());
    EXPECT_TRUE(b.verify_invariants());

    RBTree<int> c(std::move(a));
    EXPECT_TRUE(a.empty());
    EXPECT_TRUE(a.insert(42));
    EXPECT_TRUE(a.verify_invariants());
    EXPECT_EQ(c.size(), 7U);

    RBTree<int> empty;
    EXPECT_EQ(empty.black_height(), 0);
    EXPECT_THROW((void)empty.min(), std::out_of_range);
    EXPECT_THROW((void)empty.max(), std::out_of_range);
}

} // namespace
