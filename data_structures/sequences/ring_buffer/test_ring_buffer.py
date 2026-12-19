import unittest
from ring_buffer import RingBuffer


class TestRingBuffer(unittest.TestCase):
    def test_wrap_around_and_resize(self) -> None:
        rb: RingBuffer[int] = RingBuffer(4)
        for v in (1, 2, 3):
            rb.push_back(v)
        self.assertEqual(rb.pop_front(), 1)
        rb.push_back(4)
        rb.push_back(5)
        self.assertEqual(rb.capacity, 4)
        rb.push_back(6)
        self.assertEqual(rb.capacity, 8)
        rb.push_front(1)
        self.assertEqual(rb.to_list(), [1, 2, 3, 4, 5, 6])
        self.assertEqual(rb.front(), 1)
        self.assertEqual(rb.back(), 6)
        self.assertEqual(rb.at(2), 3)
        self.assertEqual(rb.pop_back(), 6)
        rb.clear()
        self.assertTrue(rb.empty)

    def test_validation(self) -> None:
        with self.assertRaises(ValueError):
            RingBuffer(-1)
        rb: RingBuffer[int] = RingBuffer()
        with self.assertRaises(IndexError):
            rb.pop_front()
        with self.assertRaises(IndexError):
            rb.pop_back()
        with self.assertRaises(IndexError):
            rb.front()
        with self.assertRaises(IndexError):
            rb.at(0)
        rb.reserve(8)
        self.assertEqual(rb.capacity, 8)


if __name__ == "__main__":
    unittest.main()
