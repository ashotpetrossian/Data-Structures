import random
import unittest
from fenwick_tree import FenwickTree


class TestFenwickTree(unittest.TestCase):
    def test_build_updates_ranges_and_lower_bound(self) -> None:
        bit = FenwickTree([3, 2, -1, 6, 5, 4, -3, 3])
        self.assertEqual(len(bit), 8)
        self.assertEqual(bit.prefix_sum(0), 3)
        self.assertEqual(bit.prefix_sum(7), 19)
        self.assertEqual(bit.range_sum(2, 5), 14)

        bit.add(2, 5)
        self.assertEqual(bit.get(2), 4)
        self.assertEqual(bit.range_sum(2, 5), 19)

        bit.set(0, 10)
        self.assertEqual(bit.prefix_sum(1), 12)

        freq = FenwickTree([1, 0, 2, 1, 3])
        self.assertEqual(freq.lower_bound(0), 0)
        self.assertEqual(freq.lower_bound(1), 0)
        self.assertEqual(freq.lower_bound(2), 2)
        self.assertEqual(freq.lower_bound(3), 2)
        self.assertEqual(freq.lower_bound(4), 3)
        self.assertEqual(freq.lower_bound(7), 4)
        self.assertEqual(freq.lower_bound(8), 5)

    def test_randomized_oracle(self) -> None:
        rng = random.Random(77)
        arr = [rng.randint(-50, 50) for _ in range(40)]
        bit = FenwickTree(arr)
        for _ in range(200):
            idx = rng.randrange(len(arr))
            delta = rng.randint(-100, 100)
            arr[idx] += delta
            bit.add(idx, delta)
            a, b = rng.randrange(len(arr)), rng.randrange(len(arr))
            l, r = min(a, b), max(a, b)
            self.assertEqual(bit.range_sum(l, r), sum(arr[l : r + 1]))

    def test_validation(self) -> None:
        empty = FenwickTree(0)
        self.assertTrue(empty.empty)
        self.assertEqual(empty.lower_bound(1), 0)
        with self.assertRaises(ValueError):
            FenwickTree(-1)
        with self.assertRaises(TypeError):
            FenwickTree(True)
        with self.assertRaises(IndexError):
            empty.prefix_sum(0)
        bit = FenwickTree([1, 2, 3])
        with self.assertRaises(ValueError):
            bit.range_sum(2, 1)
        with self.assertRaises(IndexError):
            bit.range_sum(0, 3)


if __name__ == "__main__":
    unittest.main()
