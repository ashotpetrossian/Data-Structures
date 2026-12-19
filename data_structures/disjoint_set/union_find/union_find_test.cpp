#include "data_structures/disjoint_set/union_find/union_find.hpp"

#include <cstddef>
#include <gtest/gtest.h>
#include <stdexcept>
#include <vector>

namespace {

using ds::disjoint_set::UnionFind;

TEST(UnionFindTest, UniteBySizePathCompressionAndComponents) {
    UnionFind uf(6);
    EXPECT_EQ(uf.size(), 6U);
    EXPECT_EQ(uf.num_components(), 6U);

    EXPECT_TRUE(uf.unite(0, 1));
    EXPECT_TRUE(uf.unite(2, 3));
    EXPECT_TRUE(uf.unite(1, 3));
    EXPECT_FALSE(uf.unite(0, 2)); // already connected

    EXPECT_TRUE(uf.connected(0, 3));
    EXPECT_FALSE(uf.connected(0, 4));
    EXPECT_EQ(uf.component_size(0), 4U);
    EXPECT_EQ(uf.num_components(), 3U);

    const std::size_t r = uf.find(0);
    EXPECT_EQ(uf.find_const(0), r); // path compressed directly to root

    const auto groups = uf.components();
    EXPECT_EQ(groups.size(), 3U);

    // Dynamic add_element + copy assignment (old const m_size broke assignment!)
    const std::size_t extra = uf.add_element();
    EXPECT_EQ(extra, 6U);
    EXPECT_EQ(uf.num_components(), 4U);
    EXPECT_TRUE(uf.unite(4, 6));
    EXPECT_EQ(uf.component_size(6), 2U);

    UnionFind assigned(2);
    assigned = uf;
    EXPECT_EQ(assigned.size(), 7U);
    EXPECT_TRUE(assigned.connected(0, 3));

    assigned.reset();
    EXPECT_EQ(assigned.num_components(), 7U);
    EXPECT_FALSE(assigned.connected(0, 3));
}

TEST(UnionFindTest, TournamentMergeCompressionZeroSingleAndBoundsValidation) {
    // Balanced pairwise tournament merge builds a true height-log2(4096) = 12 tree
    // before path compression flattens it!
    constexpr std::size_t kN = 4096;
    UnionFind uf(kN);
    for (std::size_t stride = 1; stride < kN; stride *= 2) {
        for (std::size_t i = 0; i < kN; i += 2 * stride) {
            EXPECT_TRUE(uf.unite(i, i + stride));
        }
    }
    EXPECT_EQ(uf.num_components(), 1U);
    EXPECT_EQ(uf.component_size(kN - 1), kN);
    const std::size_t root = uf.find(kN - 1);
    EXPECT_EQ(uf.find_const(kN - 1), root);

    // Zero-element and single-element edge cases
    UnionFind empty(0);
    EXPECT_TRUE(empty.empty());
    EXPECT_EQ(empty.num_components(), 0U);
    EXPECT_TRUE(empty.components().empty());
    EXPECT_EQ(empty.add_element(), 0U);
    EXPECT_EQ(empty.size(), 1U);

    UnionFind single(1);
    EXPECT_EQ(single.find(0), 0U);
    EXPECT_FALSE(single.unite(0, 0));
    EXPECT_EQ(single.component_size(0), 1U);

    UnionFind small(2);
    EXPECT_THROW((void)small.find(2), std::out_of_range);
    EXPECT_THROW((void)small.find_const(2), std::out_of_range);
    EXPECT_THROW((void)small.unite(0, 2), std::out_of_range);
    EXPECT_THROW((void)small.connected(0, 2), std::out_of_range);
    EXPECT_THROW((void)small.component_size(2), std::out_of_range);
}

} // namespace
