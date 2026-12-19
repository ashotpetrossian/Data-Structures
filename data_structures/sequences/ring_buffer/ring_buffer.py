"""Dynamically resizing Circular Deque / Ring Buffer with O(1) amortized ends & wrap-around."""

from __future__ import annotations

from typing import Generic, Optional, TypeVar

T = TypeVar("T")


class RingBuffer(Generic[T]):
    """Circular buffer supporting O(1) amortized push/pop at both ends and O(1) indexing."""

    def __init__(self, initial_capacity: int = 0) -> None:
        if initial_capacity < 0:
            raise ValueError("initial_capacity must be non-negative")
        self._cap = initial_capacity
        self._data: list[Optional[T]] = [None] * initial_capacity
        self._head = 0
        self._size = 0

    def __len__(self) -> int:
        return self._size

    @property
    def size(self) -> int:
        return self._size

    @property
    def capacity(self) -> int:
        return self._cap

    @property
    def empty(self) -> bool:
        return self._size == 0

    def _slot(self, offset: int) -> int:
        return (self._head + offset) % self._cap

    def _reallocate(self, new_cap: int) -> None:
        new_data: list[Optional[T]] = [None] * new_cap
        for i in range(self._size):
            new_data[i] = self._data[self._slot(i)]
        self._data = new_data
        self._cap = new_cap
        self._head = 0

    def reserve(self, new_cap: int) -> None:
        if new_cap > self._cap:
            self._reallocate(new_cap)

    def _ensure_space(self) -> None:
        if self._size == self._cap:
            self._reallocate(4 if self._cap == 0 else self._cap * 2)

    def push_back(self, value: T) -> None:
        self._ensure_space()
        self._data[self._slot(self._size)] = value
        self._size += 1

    def push_front(self, value: T) -> None:
        self._ensure_space()
        self._head = (self._head - 1) % self._cap
        self._data[self._head] = value
        self._size += 1

    def pop_front(self) -> T:
        if self._size == 0:
            raise IndexError("RingBuffer is empty")
        val = self._data[self._head]
        self._data[self._head] = None  # release reference immediately
        self._head = (self._head + 1) % self._cap
        self._size -= 1
        if self._size == 0:
            self._head = 0
        return val  # type: ignore[return-value]

    def pop_back(self) -> T:
        if self._size == 0:
            raise IndexError("RingBuffer is empty")
        slot = self._slot(self._size - 1)
        val = self._data[slot]
        self._data[slot] = None
        self._size -= 1
        if self._size == 0:
            self._head = 0
        return val  # type: ignore[return-value]

    def front(self) -> T:
        if self._size == 0:
            raise IndexError("RingBuffer is empty")
        return self._data[self._head]  # type: ignore[return-value]

    def back(self) -> T:
        if self._size == 0:
            raise IndexError("RingBuffer is empty")
        return self._data[self._slot(self._size - 1)]  # type: ignore[return-value]

    def at(self, index: int) -> T:
        if not (0 <= index < self._size):
            raise IndexError("RingBuffer index out of range")
        return self._data[self._slot(index)]  # type: ignore[return-value]

    def clear(self) -> None:
        for i in range(self._size):
            self._data[self._slot(i)] = None
        self._head = 0
        self._size = 0

    def to_list(self) -> list[T]:
        return [self._data[self._slot(i)] for i in range(self._size)]  # type: ignore[misc]
