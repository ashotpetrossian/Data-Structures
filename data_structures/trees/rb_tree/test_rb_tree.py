import random
import unittest
from rb_tree import RBTree


class TestRBTree(unittest.TestCase):
    def test_insert_delete_and_missing_keys(self) -> None:
        t: RBTree[int] = RBTree()
        self.assertFalse(t.remove(99))
        for v in (10, 20, 30, 15, 25, 5, 1, 8):
            self.assertTrue(t.insert(v))
            self.assertTrue(t.verify_invariants())
        self.assertFalse(t.insert(20))
        self.assertFalse(t.remove(999))
        self.assertTrue(t.verify_invariants())

        for v in (1, 5, 20, 10, 8, 25, 15, 30):
            self.assertTrue(t.remove(v))
            self.assertTrue(t.verify_invariants())
        self.assertTrue(t.empty)

    def test_randomized_oracle(self) -> None:
        rng = random.Random(1337)
        t: RBTree[int] = RBTree()
        oracle: set[int] = set()
        for _ in range(800):
            key = rng.randrange(150)
            if rng.randrange(2) == 0:
                existed = key in oracle
                oracle.add(key)
                self.assertEqual(t.insert(key), not existed)
            else:
                existed = key in oracle
                oracle.discard(key)
                self.assertEqual(t.remove(key), existed)
            self.assertTrue(t.verify_invariants())
            self.assertEqual(len(t), len(oracle))
        self.assertEqual(t.inorder(), sorted(oracle))
        if oracle:
            self.assertEqual(t.min_value(), min(oracle))
            self.assertEqual(t.max_value(), max(oracle))

    def test_empty_and_helpers(self) -> None:
        t: RBTree[int] = RBTree()
        self.assertEqual(t.black_height, 0)
        with self.assertRaises(ValueError):
            t.min_value()
        with self.assertRaises(ValueError):
            t.max_value()
        for v in (10, 5, 15):
            t.insert(v)
        self.assertTrue(15 in t)
        self.assertEqual(t.level_order(), [10, 5, 15])
        t.clear()
        self.assertTrue(t.empty)


if __name__ == "__main__":
    unittest.main()
