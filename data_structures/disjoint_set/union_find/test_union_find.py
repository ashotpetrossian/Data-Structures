import unittest
from union_find import UnionFind


class TestUnionFind(unittest.TestCase):
    def test_unite_path_compression_and_components(self) -> None:
        uf = UnionFind(6)
        self.assertEqual(len(uf), 6)
        self.assertEqual(uf.num_components, 6)

        self.assertTrue(uf.unite(0, 1))
        self.assertTrue(uf.unite(2, 3))
        self.assertTrue(uf.unite(1, 3))
        self.assertFalse(uf.unite(0, 2))

        self.assertTrue(uf.connected(0, 3))
        self.assertFalse(uf.connected(0, 4))
        self.assertEqual(uf.component_size(0), 4)
        self.assertEqual(uf.num_components, 3)
        self.assertEqual(len(uf.components()), 3)

        extra = uf.add_element()
        self.assertEqual(extra, 6)
        self.assertTrue(uf.unite(4, 6))
        self.assertEqual(uf.component_size(6), 2)

        uf.reset()
        self.assertEqual(uf.num_components, 7)
        self.assertFalse(uf.connected(0, 3))

    def test_tournament_merge_and_validation(self) -> None:
        # Balanced pairwise tournament merge achieves real tree height log2(1024) = 10
        n = 1024
        uf = UnionFind(n)
        stride = 1
        while stride < n:
            for i in range(0, n, 2 * stride):
                self.assertTrue(uf.unite(i, i + stride))
            stride *= 2
        self.assertEqual(uf.num_components, 1)
        self.assertEqual(uf.component_size(n - 1), n)
        root = uf.find(n - 1)
        self.assertTrue(uf.connected(0, n - 1))
        self.assertEqual(uf.find(0), root)

        empty = UnionFind(0)
        self.assertTrue(empty.empty)
        self.assertEqual(empty.add_element(), 0)
        self.assertEqual(len(empty), 1)

        with self.assertRaises(ValueError):
            UnionFind(-1)
        with self.assertRaises(IndexError):
            uf.find(n)
        with self.assertRaises(IndexError):
            uf.unite(0, -1)
        with self.assertRaises(IndexError):
            uf.connected(0, n)
        with self.assertRaises(IndexError):
            uf.component_size(n)


if __name__ == "__main__":
    unittest.main()
