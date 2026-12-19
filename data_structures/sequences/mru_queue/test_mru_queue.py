import random
import unittest
from mru_queue import MRUQueue


class TestMRUQueue(unittest.TestCase):
    def test_leetcode_1756_example(self) -> None:
        q: MRUQueue[int] = MRUQueue(8)
        self.assertEqual(q.fetch(3), 3)
        self.assertEqual(q.fetch(5), 6)
        self.assertEqual(q.fetch(2), 2)
        self.assertEqual(q.fetch(8), 2)
        self.assertEqual(q.peek(1), 1)
        self.assertEqual(q.to_list(), [1, 4, 5, 7, 8, 3, 6, 2])

    def test_unlimited_fetches_compaction_oracle(self) -> None:
        q: MRUQueue[int] = MRUQueue(10)
        oracle = list(range(1, 11))
        rng = random.Random(555)
        for _ in range(3000):
            k = rng.randint(1, len(oracle))
            got = q.fetch(k)
            exp = oracle.pop(k - 1)
            oracle.append(exp)
            self.assertEqual(got, exp)
        self.assertEqual(q.to_list(), oracle)

    def test_generic_and_validation(self) -> None:
        sq = MRUQueue(["a", "b", "c", "d"])
        self.assertEqual(sq.fetch(2), "b")
        self.assertEqual(sq.to_list(), ["a", "c", "d", "b"])
        with self.assertRaises(ValueError):
            MRUQueue(-1)
        with self.assertRaises(TypeError):
            MRUQueue(True)
        with self.assertRaises(IndexError):
            sq.fetch(0)
        with self.assertRaises(IndexError):
            sq.fetch(5)
        with self.assertRaises(IndexError):
            sq.peek(0)

        # Single-element compaction stress & None-value preservation
        single: MRUQueue[int] = MRUQueue(1)
        for _ in range(30):
            self.assertEqual(single.fetch(1), 1)
            self.assertEqual(single.peek(1), 1)

        with_none: MRUQueue[object] = MRUQueue([None, "x", None])
        self.assertIsNone(with_none.fetch(1))
        self.assertEqual(with_none.to_list(), ["x", None, None])


if __name__ == "__main__":
    unittest.main()
