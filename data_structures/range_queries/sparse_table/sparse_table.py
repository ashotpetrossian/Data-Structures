"""Static Sparse Table for O(1) idempotent range queries (min, max, gcd, bitwise AND/OR)."""

from __future__ import annotations

from typing import Callable, Generic, Sequence, TypeVar

T = TypeVar("T")


def _default_min(a: T, b: T) -> T:
    return b if b < a else a  # type: ignore[operator]


class SparseTable(Generic[T]):
    """Answers idempotent range queries [left, right] in O(1) after O(n log n) preprocessing."""

    def __init__(
        self,
        values: Sequence[T] = (),
        op: Callable[[T, T], T] = _default_min,
    ) -> None:
        self._n = len(values)
        self._op = op
        self._table: list[list[T]] = []
        if self._n == 0:
            return
        max_k = self._n.bit_length()
        self._table.append(list(values))
        for j in range(1, max_k):
            span = 1 << j
            half = span >> 1
            prev = self._table[j - 1]
            row = [op(prev[i], prev[i + half]) for i in range(self._n - span + 1)]
            self._table.append(row)

    def __len__(self) -> int:
        return self._n

    @property
    def size(self) -> int:
        return self._n

    @property
    def empty(self) -> bool:
        return self._n == 0

    def query(self, left: int, right: int) -> T:
        if left > right:
            raise ValueError("left must be <= right")
        if left < 0 or right >= self._n:
            raise IndexError("SparseTable query index out of range")
        length = right - left + 1
        k = length.bit_length() - 1
        span = 1 << k
        return self._op(self._table[k][left], self._table[k][right + 1 - span])
