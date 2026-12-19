import math
import unittest
from sparse_table import SparseTable


class TestSparseTable(unittest.TestCase):
    def test_exhaustive_rmq(self) -> None:
        arr = [7, 2, 3, 0, 5, 10, 3, 12, 18]
        st = SparseTable(arr)
        self.assertEqual(len(st), len(arr))
        for l in range(len(arr)):
            for r in range(l, len(arr)):
                self.assertEqual(st.query(l, r), min(arr[l : r + 1]))

    def test_custom_idempotent_ops(self) -> None:
        arr = [12, 18, 24, 36, 15, 30]
        st_max = SparseTable(arr, op=max)
        self.assertEqual(st_max.query(0, 5), 36)
        self.assertEqual(st_max.query(4, 5), 30)

        st_gcd = SparseTable(arr, op=math.gcd)
        self.assertEqual(st_gcd.query(0, 3), 6)
        self.assertEqual(st_gcd.query(2, 5), 3)
        self.assertEqual(st_gcd.query(4, 5), 15)

    def test_validation(self) -> None:
        empty: SparseTable[int] = SparseTable([])
        self.assertTrue(empty.empty)
        with self.assertRaises(IndexError):
            empty.query(0, 0)
        single = SparseTable([42])
        self.assertEqual(single.query(0, 0), 42)
        with self.assertRaises(ValueError):
            single.query(1, 0)
        with self.assertRaises(IndexError):
            single.query(0, 1)


if __name__ == "__main__":
    unittest.main()
