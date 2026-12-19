"""Probabilistic Skip List with O(log n) expected search, insert, remove, and range queries."""

from __future__ import annotations

import random
from typing import Generic, Optional, TypeVar

T = TypeVar("T")


class _Node(Generic[T]):
    __slots__ = ("value", "forward")

    def __init__(self, value: Optional[T], level: int) -> None:
        self.value: Optional[T] = value
        self.forward: list[Optional[_Node[T]]] = [None] * level


class SkipList(Generic[T]):
    """Layered express-lane ordered set with deterministic seed option and zero recursion."""

    def __init__(
        self,
        seed: int = 42,
        promotion_prob: float = 0.5,
        max_level: int = 32,
    ) -> None:
        if max_level < 1:
            raise ValueError("max_level must be >= 1")
        if not (0.0 < promotion_prob < 1.0):
            raise ValueError("promotion_prob must be in (0, 1)")
        self._max_level = max_level
        self._prob = promotion_prob
        self._rng = random.Random(seed)
        self._head: _Node[T] = _Node(None, max_level)
        self._level = 1
        self._size = 0

    def __len__(self) -> int:
        return self._size

    def __contains__(self, value: object) -> bool:
        return self.contains(value)  # type: ignore[arg-type]

    @property
    def size(self) -> int:
        return self._size

    @property
    def empty(self) -> bool:
        return self._size == 0

    @property
    def height(self) -> int:
        return 0 if self._size == 0 else self._level

    def _random_level(self) -> int:
        lvl = 1
        while lvl < self._max_level and self._rng.random() < self._prob:
            lvl += 1
        return lvl

    def _lower_bound_node(self, value: T) -> Optional[_Node[T]]:
        curr = self._head
        for lvl in range(self._level - 1, -1, -1):
            while curr.forward[lvl] is not None and curr.forward[lvl].value < value:  # type: ignore[operator]
                nxt = curr.forward[lvl]
                assert nxt is not None
                curr = nxt
        return curr.forward[0]

    def contains(self, value: T) -> bool:
        cand = self._lower_bound_node(value)
        return cand is not None and not (value < cand.value)  # type: ignore[operator]

    def lower_bound(self, value: T) -> Optional[T]:
        cand = self._lower_bound_node(value)
        return None if cand is None else cand.value

    def insert(self, value: T) -> bool:
        update: list[_Node[T]] = [self._head] * self._max_level
        curr = self._head
        for lvl in range(self._level - 1, -1, -1):
            while curr.forward[lvl] is not None and curr.forward[lvl].value < value:  # type: ignore[operator]
                nxt = curr.forward[lvl]
                assert nxt is not None
                curr = nxt
            update[lvl] = curr

        nxt = curr.forward[0]
        if nxt is not None and not (value < nxt.value):  # type: ignore[operator]
            return False

        new_lvl = self._random_level()
        if new_lvl > self._level:
            self._level = new_lvl
        node = _Node(value, new_lvl)
        for i in range(new_lvl):
            node.forward[i] = update[i].forward[i]
            update[i].forward[i] = node
        self._size += 1
        return True

    def remove(self, value: T) -> bool:
        update: list[_Node[T]] = [self._head] * self._level
        curr = self._head
        for lvl in range(self._level - 1, -1, -1):
            while curr.forward[lvl] is not None and curr.forward[lvl].value < value:  # type: ignore[operator]
                nxt = curr.forward[lvl]
                assert nxt is not None
                curr = nxt
            update[lvl] = curr

        target = curr.forward[0]
        if target is None or value < target.value:  # type: ignore[operator]
            return False

        for i in range(self._level):
            if update[i].forward[i] is not target:
                break
            update[i].forward[i] = target.forward[i]
        while self._level > 1 and self._head.forward[self._level - 1] is None:
            self._level -= 1
        self._size -= 1
        return True

    def range_query(self, lo: T, hi: T) -> list[T]:
        if hi < lo:  # type: ignore[operator]
            return []
        out: list[T] = []
        curr = self._lower_bound_node(lo)
        while curr is not None and not (hi < curr.value):  # type: ignore[operator]
            assert curr.value is not None
            out.append(curr.value)
            curr = curr.forward[0]
        return out

    def to_list(self) -> list[T]:
        out: list[T] = []
        curr = self._head.forward[0]
        while curr is not None:
            assert curr.value is not None
            out.append(curr.value)
            curr = curr.forward[0]
        return out

    def clear(self) -> None:
        self._head.forward = [None] * self._max_level
        self._level = 1
        self._size = 0
