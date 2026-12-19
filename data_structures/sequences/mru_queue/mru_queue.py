"""Most-Recently-Used (MRU) Queue reusing FenwickTree + O(log n) binary lifting & compaction."""

from __future__ import annotations

import importlib.util
import pathlib
from typing import Generic, Sequence, TypeVar, cast

_FENWICK_PATH = pathlib.Path(__file__).resolve().parents[2] / "range_queries" / "fenwick_tree" / "fenwick_tree.py"
_SPEC = importlib.util.spec_from_file_location("_ds_mru_fenwick_tree", _FENWICK_PATH)
if _SPEC is None or _SPEC.loader is None:
    raise ImportError(f"Could not load FenwickTree module from {_FENWICK_PATH}")
_FENWICK_MOD = importlib.util.module_from_spec(_SPEC)
_SPEC.loader.exec_module(_FENWICK_MOD)
FenwickTree = _FENWICK_MOD.FenwickTree

T = TypeVar("T")
_EMPTY = object()


class MRUQueue(Generic[T]):
    """1-based MRU queue with O(log n) amortized fetch(k) and unlimited compaction-backed fetches."""

    def __init__(self, n_or_items: int | Sequence[T]) -> None:
        if isinstance(n_or_items, bool):
            raise TypeError("MRUQueue expects an int size or sequence of items, not bool")
        if isinstance(n_or_items, int):
            if n_or_items < 0:
                raise ValueError("MRUQueue size must be non-negative")
            items: list[T] = list(range(1, n_or_items + 1))  # type: ignore[assignment]
        else:
            items = list(n_or_items)
        self._active_size = 0
        self._tail = 0
        self._slots: list[object] = []
        self._bit = FenwickTree(0)
        self._initialize(items)

    def __len__(self) -> int:
        return self._active_size

    @property
    def size(self) -> int:
        return self._active_size

    @property
    def empty(self) -> bool:
        return self._active_size == 0

    def _initialize(self, items: list[T]) -> None:
        self._active_size = len(items)
        self._tail = self._active_size
        cap = max(self._active_size * 2, 8)
        self._slots = [_EMPTY] * cap
        occ = [0] * cap
        for i, item in enumerate(items):
            self._slots[i] = item
            occ[i] = 1
        self._bit = FenwickTree(occ)

    def _compact(self) -> None:
        packed = [cast(T, self._slots[i]) for i in range(self._tail) if self._slots[i] is not _EMPTY]
        self._initialize(packed)

    def _validate_k(self, k: int) -> None:
        if not (1 <= k <= self._active_size):
            raise IndexError("MRUQueue 1-based index k out of range")

    def fetch(self, k: int) -> T:
        self._validate_k(k)
        if self._tail == len(self._slots):
            self._compact()
        pos = self._bit.lower_bound(k)
        val = cast(T, self._slots[pos])
        self._slots[pos] = _EMPTY
        self._bit.add(pos, -1)

        self._slots[self._tail] = val
        self._bit.add(self._tail, 1)
        self._tail += 1
        return val

    def peek(self, k: int) -> T:
        self._validate_k(k)
        pos = self._bit.lower_bound(k)
        return cast(T, self._slots[pos])

    def to_list(self) -> list[T]:
        return [cast(T, self._slots[i]) for i in range(self._tail) if self._slots[i] is not _EMPTY]
