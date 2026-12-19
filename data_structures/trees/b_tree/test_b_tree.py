import random
import unittest
from b_tree import BTree


class TestBTree(unittest.TestCase):
    def test_splits_and_search_boundaries(self) -> None:
        bt: BTree[int] = BTree(min_degree=2)
        for v in (10, 20, 30, 40, 50, 60, 70, 80, 90):
            self.assertTrue(bt.insert(v))
            self.assertTrue(bt.verify_invariants())
        self.assertFalse(bt.insert(40))
        self.assertFalse(999 in bt)
        self.assertFalse(-5 in bt)
        self.assertTrue(50 in bt)
        self.assertEqual(bt.inorder(), [10, 20, 30, 40, 50, 60, 70, 80, 90])
        self.assertEqual(bt.height, 3)

    def test_randomized_across_degrees(self) -> None:
        for degree in (2, 3, 5):
            rng = random.Random(100 + degree)
            bt: BTree[int] = BTree(min_degree=degree)
            oracle: set[int] = set()
            for _ in range(600):
                key = rng.randrange(140)
                if rng.randrange(2) == 0:
                    existed = key in oracle
                    oracle.add(key)
                    self.assertEqual(bt.insert(key), not existed)
                else:
                    existed = key in oracle
                    oracle.discard(key)
                    self.assertEqual(bt.remove(key), existed)
                self.assertTrue(bt.verify_invariants())
                self.assertEqual(len(bt), len(oracle))
            self.assertEqual(bt.inorder(), sorted(oracle))
            for k in sorted(oracle):
                self.assertTrue(bt.remove(k))
                self.assertTrue(bt.verify_invariants())
            self.assertTrue(bt.empty)
            self.assertEqual(bt.height, 0)

    def test_validation_and_helpers(self) -> None:
        with self.assertRaises(ValueError):
            BTree(0)
        with self.assertRaises(ValueError):
            BTree(1)
        bt: BTree[int] = BTree(2)
        for v in (10, 20, 30, 40):
            bt.insert(v)
        self.assertEqual(bt.level_order_nodes(), [[20], [10], [30, 40]])
        bt.clear()
        self.assertTrue(bt.empty)


if __name__ == "__main__":
    unittest.main()
