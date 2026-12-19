import math
import random
import unittest
from segment_tree import LazySegmentTree, SegmentTree


class TestSegmentTree(unittest.TestCase):
    def test_generic_min_and_gcd(self) -> None:
        st = SegmentTree([5, 3, 7, 1, 4, 2, 8, 6])
        self.assertEqual(st.query(0, 7), 1)
        self.assertEqual(st.query(0, 2), 3)
        st.update(3, 9)
        self.assertEqual(st.query(0, 7), 2)

        gcd_st = SegmentTree([12, 18, 24, 9], combine=math.gcd)
        self.assertEqual(gcd_st.query(0, 2), 6)
        gcd_st.update(3, 30)
        self.assertEqual(gcd_st.query(0, 3), 6)

    def test_lazy_propagation_oracle(self) -> None:
        arr = [2, 1, 5, 3, 4, 6, 2, 1]
        lst = LazySegmentTree(arr)
        lst.range_add(0, 3, 3)
        for i in range(4):
            arr[i] += 3
        self.assertEqual(lst.range_sum(2, 5), sum(arr[2:6]))
        self.assertEqual(lst.range_min(2, 5), min(arr[2:6]))

        rng = random.Random(99)
        for _ in range(250):
            a, b = rng.randrange(len(arr)), rng.randrange(len(arr))
            l, r = min(a, b), max(a, b)
            if rng.randrange(2) == 0:
                delta = rng.randint(-20, 20)
                lst.range_add(l, r, delta)
                for i in range(l, r + 1):
                    arr[i] += delta
            else:
                self.assertEqual(lst.range_sum(l, r), sum(arr[l : r + 1]))
                self.assertEqual(lst.range_min(l, r), min(arr[l : r + 1]))

    def test_non_power_of_two_and_validation(self) -> None:
        single = SegmentTree([42])
        self.assertEqual(single.query(0, 0), 42)
        single.update(0, -7)
        self.assertEqual(single.query(0, 0), -7)

        odd5 = LazySegmentTree([5, 2, 8, 1, 9])
        odd5.range_add(0, 4, 0)
        odd5.range_add(1, 3, 4)
        self.assertEqual(odd5.range_sum(0, 4), 37)
        self.assertEqual(odd5.range_min(1, 4), 5)

        empty: SegmentTree[int] = SegmentTree([])
        self.assertTrue(empty.empty)
        with self.assertRaises(IndexError):
            empty.query(0, 0)
        with self.assertRaises(IndexError):
            empty.update(0, 1)

        empty_lst = LazySegmentTree([])
        self.assertTrue(empty_lst.empty)
        with self.assertRaises(IndexError):
            empty_lst.range_add(0, 0, 1)
        with self.assertRaises(IndexError):
            empty_lst.range_min(0, 0)

        lst = LazySegmentTree([10, 20])
        with self.assertRaises(ValueError):
            lst.range_add(1, 0, 5)
        with self.assertRaises(IndexError):
            lst.range_sum(0, 2)
        with self.assertRaises(ValueError):
            lst.range_min(1, 0)


if __name__ == "__main__":
    unittest.main()
