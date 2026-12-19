"""Fenwick Tree (Binary Indexed Tree) with O(n) build, O(log n) queries & binary lifting."""

from __future__ import annotations

from typing import Sequence


class FenwickTree:
    """0-based Binary Indexed Tree supporting prefix sums, range sums, and O(log n) lower_bound."""

    def __init__(self, size_or_values: int | Sequence[int] = 0) -> None:
        if isinstance(size_or_values, bool):
            raise TypeError("FenwickTree expects an int size or sequence of ints, not bool")
        if isinstance(size_or_values, int):
            if size_or_values < 0:
                raise ValueError("FenwickTree size must be non-negative")
            self._n = size_or_values
            self._tree = [0] * (self._n + 1)
        else:
            vals = list(size_or_values)
            self._n = len(vals)
            self._tree = [0] * (self._n + 1)
            for i in range(1, self._n + 1):
                self._tree[i] += vals[i - 1]
                parent = i + (i & -i)
                if parent <= self._n:
                    self._tree[parent] += self._tree[i]

    def __len__(self) -> int:
        return self._n

    @property
    def size(self) -> int:
        return self._n

    @property
    def empty(self) -> bool:
        return self._n == 0

    def _check_index(self, index: int) -> None:
        if not (0 <= index < self._n):
            raise IndexError("FenwickTree index out of range")

    def add(self, index: int, delta: int) -> None:
        self._check_index(index)
        i = index + 1
        while i <= self._n:
            self._tree[i] += delta
            i += i & -i

    def prefix_sum(self, index: int) -> int:
        self._check_index(index)
        total = 0
        i = index + 1
        while i > 0:
            total += self._tree[i]
            i -= i & -i
        return total

    def range_sum(self, left: int, right: int) -> int:
        if left > right:
            raise ValueError("left must be <= right")
        self._check_index(left)
        self._check_index(right)
        return self.prefix_sum(right) if left == 0 else self.prefix_sum(right) - self.prefix_sum(left - 1)

    def get(self, index: int) -> int:
        return self.range_sum(index, index)

    def set(self, index: int, value: int) -> None:
        self.add(index, value - self.get(index))

    def lower_bound(self, target: int) -> int:
        """Smallest 0-based index i with prefix_sum(i) >= target (for non-negative values)."""
        if self._n == 0 or target <= 0:
            return 0
        pos = 0
        acc = 0
        step = 1 << (self._n.bit_length() - 1)
        while step > 0:
            if pos + step <= self._n and acc + self._tree[pos + step] < target:
                pos += step
                acc += self._tree[pos]
            step >>= 1
        return pos
