#include "data_structures/trees/avl_tree/avl_tree.hpp"

#include <functional>
#include <gtest/gtest.h>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using ds::trees::AVLTree;

TEST(AVLTreeTest, AllFourRotationCasesAndLevelOrderRegression) {
    // LR Double Rotation: 30 -> 10 -> 20 => root becomes 20, level order [20, 10, 30]
    AVLTree<int> lr;
    EXPECT_TRUE(lr.insert(30));
    EXPECT_TRUE(lr.insert(10));
    EXPECT_TRUE(lr.insert(20));
    EXPECT_FALSE(lr.insert(20)); // duplicate rejected
    EXPECT_EQ(lr.level_order(), (std::vector<int>{20, 10, 30}));
    EXPECT_EQ(lr.inorder(), (std::vector<int>{10, 20, 30}));
    EXPECT_EQ(lr.height(), 2);
    EXPECT_TRUE(lr.verify_invariants());

    // RL Double Rotation: 10 -> 30 -> 20 => root becomes 20
    AVLTree<int> rl;
    rl.insert(10); rl.insert(30); rl.insert(20);
    EXPECT_EQ(rl.level_order(), (std::vector<int>{20, 10, 30}));
    EXPECT_TRUE(rl.verify_invariants());

    // RR Single Left Rotation: 10 -> 20 -> 30
    AVLTree<int> rr;
    rr.insert(10); rr.insert(20); rr.insert(30);
    EXPECT_EQ(rr.level_order(), (std::vector<int>{20, 10, 30}));
    EXPECT_TRUE(rr.verify_invariants());

    // LL Single Right Rotation: 30 -> 20 -> 10
    AVLTree<int> ll;
    ll.insert(30); ll.insert(20); ll.insert(10);
    EXPECT_EQ(ll.level_order(), (std::vector<int>{20, 10, 30}));
    EXPECT_TRUE(ll.verify_invariants());
}

TEST(AVLTreeTest, AscendingStressMaintainsLogarithmicHeight) {
    AVLTree<int> tree;
    for (int i = 1; i <= 1023; ++i) {
        EXPECT_TRUE(tree.insert(i));
    }
    EXPECT_EQ(tree.size(), 1023U);
    EXPECT_LE(tree.height(), 11); // exact perfect tree is 10; AVL <= 1.44*log2(1024)
    EXPECT_EQ(tree.min(), 1);
    EXPECT_EQ(tree.max(), 1023);
    EXPECT_TRUE(tree.verify_invariants());
}

TEST(AVLTreeTest, RandomizedInsertDeleteMatchesStdSetOracle) {
    AVLTree<int> tree;
    std::set<int> oracle;
    std::mt19937 rng(42U);

    for (int step = 0; step < 1000; ++step) {
        const int key = static_cast<int>(rng() % 200);
        if (rng() % 3 != 0) {
            EXPECT_EQ(tree.insert(key), oracle.insert(key).second);
        } else {
            EXPECT_EQ(tree.remove(key), oracle.erase(key) > 0);
        }
        ASSERT_TRUE(tree.verify_invariants());
        ASSERT_EQ(tree.size(), oracle.size());
    }

    const std::vector<int> expected(oracle.begin(), oracle.end());
    EXPECT_EQ(tree.inorder(), expected);
    for (int k = 0; k < 200; ++k) {
        EXPECT_EQ(tree.contains(k), oracle.contains(k));
    }
}

TEST(AVLTreeTest, DeepCopyMoveCustomComparatorAndEmptyExceptions) {
    AVLTree<std::string> a;
    a.insert("delta"); a.insert("alpha"); a.insert("charlie"); a.insert("bravo");

    AVLTree<std::string> b(a); // deep copy
    EXPECT_TRUE(b.remove("alpha"));
    EXPECT_TRUE(a.contains("alpha")); // original unaffected
    EXPECT_FALSE(b.contains("alpha"));

    AVLTree<std::string> c(std::move(a)); // move ctor
    EXPECT_TRUE(a.empty());
    EXPECT_EQ(a.height(), 0);
    EXPECT_TRUE(a.insert("fresh")); // moved-from object remains valid
    EXPECT_EQ(c.size(), 4U);

    // Custom descending comparator
    AVLTree<int, std::greater<int>> desc;
    for (int v : {1, 5, 3, 9, 2}) desc.insert(v);
    EXPECT_EQ(desc.inorder(), (std::vector<int>{9, 5, 3, 2, 1}));
    EXPECT_TRUE(desc.verify_invariants());

    // Empty exceptions
    AVLTree<int> empty;
    EXPECT_FALSE(empty.remove(1));
    EXPECT_THROW((void)empty.min(), std::out_of_range);
    EXPECT_THROW((void)empty.max(), std::out_of_range);
}

} // namespace
