import random
import unittest
from skip_list import SkipList


class TestSkipList(unittest.TestCase):
    def test_operations_and_range_query(self) -> None:
        sl: SkipList[int] = SkipList(seed=12345)
        for v in (3, 6, 7, 9, 12, 19, 17, 26, 21, 25):
            self.assertTrue(sl.insert(v))
        self.assertFalse(sl.insert(19))
        self.assertEqual(len(sl), 10)
        self.assertTrue(19 in sl)
        self.assertFalse(18 in sl)
        self.assertEqual(sl.lower_bound(18), 19)
        self.assertIsNone(sl.lower_bound(100))
        self.assertEqual(sl.range_query(9, 21), [9, 12, 17, 19, 21])
        self.assertEqual(sl.range_query(25, 10), [])

        self.assertTrue(sl.remove(19))
        self.assertFalse(sl.remove(19))
        self.assertEqual(sl.size, 9)

    def test_randomized_oracle_and_validation(self) -> None:
        rng = random.Random(2026)
        sl: SkipList[int] = SkipList(seed=2026)
        oracle: set[int] = set()
        for _ in range(700):
            key = rng.randrange(150)
            if rng.randrange(2) == 0:
                existed = key in oracle
                oracle.add(key)
                self.assertEqual(sl.insert(key), not existed)
            else:
                existed = key in oracle
                oracle.discard(key)
                self.assertEqual(sl.remove(key), existed)
            self.assertEqual(len(sl), len(oracle))
        self.assertEqual(sl.to_list(), sorted(oracle))
        sl.clear()
        self.assertTrue(sl.empty)

        with self.assertRaises(ValueError):
            SkipList(max_level=0)
        with self.assertRaises(ValueError):
            SkipList(promotion_prob=1.0)


if __name__ == "__main__":
    unittest.main()
