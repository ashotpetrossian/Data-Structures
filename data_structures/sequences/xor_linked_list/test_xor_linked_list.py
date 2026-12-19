import unittest
from xor_linked_list import XorLinkedList


class TestXorLinkedList(unittest.TestCase):
    def test_operations_and_o1_reverse(self) -> None:
        lst: XorLinkedList[int] = XorLinkedList()
        lst.push_back(20)
        lst.push_front(10)
        lst.push_back(40)
        lst.insert(2, 30)
        self.assertEqual(lst.to_list(), [10, 20, 30, 40])
        self.assertEqual(list(reversed(lst)), [40, 30, 20, 10])
        self.assertEqual(lst.front(), 10)
        self.assertEqual(lst.back(), 40)

        lst.reverse()
        self.assertEqual(lst.to_list(), [40, 30, 20, 10])
        self.assertEqual(lst.erase(1), 30)
        self.assertEqual(lst.to_list(), [40, 20, 10])
        self.assertEqual(lst.pop_front(), 40)
        self.assertEqual(lst.pop_back(), 10)
        self.assertEqual(lst.pop_front(), 20)
        self.assertTrue(lst.empty)

    def test_validation(self) -> None:
        empty: XorLinkedList[int] = XorLinkedList()
        with self.assertRaises(IndexError):
            empty.pop_front()
        with self.assertRaises(IndexError):
            empty.pop_back()
        with self.assertRaises(IndexError):
            empty.front()
        with self.assertRaises(IndexError):
            empty.insert(1, 5)
        with self.assertRaises(IndexError):
            empty.erase(0)


if __name__ == "__main__":
    unittest.main()
