import random
import unittest
from avl_tree import AVLTree


class TestAVLTree(unittest.TestCase):
    def test_all_four_rotations_and_level_order(self) -> None:
        for seq in ([30, 10, 20], [10, 30, 20], [10, 20, 30], [30, 20, 10]):
            t: AVLTree[int] = AVLTree()
            for v in seq:
                self.assertTrue(t.insert(v))
            self.assertFalse(t.insert(20))
            self.assertEqual(t.level_order(), [20, 10, 30])
            self.assertEqual(t.inorder(), [10, 20, 30])
            self.assertEqual(t.height, 2)
            self.assertTrue(t.verify_invariants())

    def test_ascending_stress_logarithmic_height(self) -> None:
        t: AVLTree[int] = AVLTree()
        for i in range(1, 512):
            self.assertTrue(t.insert(i))
        self.assertEqual(len(t), 511)
        self.assertLessEqual(t.height, 10)
        self.assertEqual(t.min_value(), 1)
        self.assertEqual(t.max_value(), 511)
        self.assertTrue(t.verify_invariants())

    def test_randomized_oracle(self) -> None:
        rng = random.Random(42)
        t: AVLTree[int] = AVLTree()
        oracle: set[int] = set()
        for _ in range(500):
            key = rng.randrange(120)
            if rng.randrange(3) != 0:
                existed = key in oracle
                oracle.add(key)
                self.assertEqual(t.insert(key), not existed)
            else:
                existed = key in oracle
                oracle.discard(key)
                self.assertEqual(t.remove(key), existed)
            self.assertTrue(t.verify_invariants())
            self.assertEqual(t.size, len(oracle))
        self.assertEqual(t.inorder(), sorted(oracle))

    def test_empty_and_traversals(self) -> None:
        t: AVLTree[int] = AVLTree()
        self.assertTrue(t.empty)
        self.assertFalse(t.remove(5))
        with self.assertRaises(ValueError):
            t.min_value()
        with self.assertRaises(ValueError):
            t.max_value()
        for v in [20, 10, 30]:
            t.insert(v)
        self.assertEqual(t.preorder(), [20, 10, 30])
        self.assertEqual(t.postorder(), [10, 30, 20])
        self.assertTrue(10 in t)
        t.clear()
        self.assertTrue(t.empty)


if __name__ == "__main__":
    unittest.main()
