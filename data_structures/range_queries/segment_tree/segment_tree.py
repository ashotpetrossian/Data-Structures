"""Generic Segment Tree and Lazy Propagation Segment Tree in O(log n) per operation."""

from __future__ import annotations

from typing import Callable, Generic, Optional, Sequence, TypeVar, cast

T = TypeVar("T")


def _default_min(a: T, b: T) -> T:
    return b if b < a else a  # type: ignore[operator]


class SegmentTree(Generic[T]):
    """Generic Segment Tree supporting O(n) build, O(log n) point updates and range queries."""

    def __init__(
        self,
        values: Sequence[T] = (),
        combine: Callable[[T, T], T] = _default_min,
    ) -> None:
        vals = list(values)
        self._n = len(vals)
        self._combine = combine
        self._tree: list[Optional[T]] = [None] * (4 * self._n) if self._n > 0 else []
        if self._n > 0:
            self._build(vals, 1, 0, self._n - 1)

    def __len__(self) -> int:
        return self._n

    @property
    def size(self) -> int:
        return self._n

    @property
    def empty(self) -> bool:
        return self._n == 0

    def _build(self, vals: list[T], node: int, l: int, r: int) -> None:
        if l == r:
            self._tree[node] = vals[l]
            return
        mid = (l + r) // 2
        self._build(vals, 2 * node, l, mid)
        self._build(vals, 2 * node + 1, mid + 1, r)
        self._tree[node] = self._combine(cast(T, self._tree[2 * node]), cast(T, self._tree[2 * node + 1]))

    def update(self, index: int, value: T) -> None:
        if not (0 <= index < self._n):
            raise IndexError("SegmentTree update index out of range")

        def _upd(node: int, l: int, r: int) -> None:
            if l == r:
                self._tree[node] = value
                return
            mid = (l + r) // 2
            if index <= mid:
                _upd(2 * node, l, mid)
            else:
                _upd(2 * node + 1, mid + 1, r)
            self._tree[node] = self._combine(cast(T, self._tree[2 * node]), cast(T, self._tree[2 * node + 1]))

        _upd(1, 0, self._n - 1)

    def query(self, left: int, right: int) -> T:
        if left > right:
            raise ValueError("left must be <= right")
        if left < 0 or right >= self._n:
            raise IndexError("SegmentTree query index out of range")

        def _qry(node: int, l: int, r: int) -> T:
            if left <= l and r <= right:
                return cast(T, self._tree[node])
            mid = (l + r) // 2
            if right <= mid:
                return _qry(2 * node, l, mid)
            if left > mid:
                return _qry(2 * node + 1, mid + 1, r)
            return self._combine(_qry(2 * node, l, mid), _qry(2 * node + 1, mid + 1, r))

        return _qry(1, 0, self._n - 1)


class LazySegmentTree:
    """Segment Tree with Lazy Propagation supporting O(log n) range_add, range_sum, range_min."""

    def __init__(self, values: Sequence[int] = ()) -> None:
        vals = list(values)
        self._n = len(vals)
        self._sum = [0] * (4 * self._n)
        self._min = [0] * (4 * self._n)
        self._lazy = [0] * (4 * self._n)
        if self._n > 0:
            self._build(vals, 1, 0, self._n - 1)

    def __len__(self) -> int:
        return self._n

    @property
    def size(self) -> int:
        return self._n

    @property
    def empty(self) -> bool:
        return self._n == 0

    def _validate(self, left: int, right: int) -> None:
        if left > right:
            raise ValueError("left must be <= right")
        if left < 0 or right >= self._n:
            raise IndexError("LazySegmentTree index out of range")

    def _build(self, vals: list[int], node: int, l: int, r: int) -> None:
        if l == r:
            self._sum[node] = vals[l]
            self._min[node] = vals[l]
            return
        mid = (l + r) // 2
        self._build(vals, 2 * node, l, mid)
        self._build(vals, 2 * node + 1, mid + 1, r)
        self._sum[node] = self._sum[2 * node] + self._sum[2 * node + 1]
        self._min[node] = min(self._min[2 * node], self._min[2 * node + 1])

    def _apply(self, node: int, l: int, r: int, delta: int) -> None:
        self._sum[node] += delta * (r - l + 1)
        self._min[node] += delta
        self._lazy[node] += delta

    def _push(self, node: int, l: int, r: int) -> None:
        tag = self._lazy[node]
        if tag != 0:
            mid = (l + r) // 2
            self._apply(2 * node, l, mid, tag)
            self._apply(2 * node + 1, mid + 1, r, tag)
            self._lazy[node] = 0

    def range_add(self, left: int, right: int, delta: int) -> None:
        self._validate(left, right)
        if delta == 0:
            return

        def _upd(node: int, l: int, r: int) -> None:
            if left <= l and r <= right:
                self._apply(node, l, r, delta)
                return
            self._push(node, l, r)
            mid = (l + r) // 2
            if left <= mid:
                _upd(2 * node, l, mid)
            if right > mid:
                _upd(2 * node + 1, mid + 1, r)
            self._sum[node] = self._sum[2 * node] + self._sum[2 * node + 1]
            self._min[node] = min(self._min[2 * node], self._min[2 * node + 1])

        _upd(1, 0, self._n - 1)

    def range_sum(self, left: int, right: int) -> int:
        self._validate(left, right)

        def _qry(node: int, l: int, r: int, carried: int) -> int:
            if left <= l and r <= right:
                return self._sum[node] + carried * (r - l + 1)
            nxt = carried + self._lazy[node]
            mid = (l + r) // 2
            total = 0
            if left <= mid:
                total += _qry(2 * node, l, mid, nxt)
            if right > mid:
                total += _qry(2 * node + 1, mid + 1, r, nxt)
            return total

        return _qry(1, 0, self._n - 1, 0)

    def range_min(self, left: int, right: int) -> int:
        self._validate(left, right)

        def _qry(node: int, l: int, r: int, carried: int) -> int:
            if left <= l and r <= right:
                return self._min[node] + carried
            nxt = carried + self._lazy[node]
            mid = (l + r) // 2
            if right <= mid:
                return _qry(2 * node, l, mid, nxt)
            if left > mid:
                return _qry(2 * node + 1, mid + 1, r, nxt)
            return min(_qry(2 * node, l, mid, nxt), _qry(2 * node + 1, mid + 1, r, nxt))

        return _qry(1, 0, self._n - 1, 0)
