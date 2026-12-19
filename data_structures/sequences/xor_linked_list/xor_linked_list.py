"""Memory-Efficient XOR Doubly-Linked List using a safe 1-based slot-index XOR pool."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Generic, Iterator, TypeVar

T = TypeVar("T")


@dataclass
class _Node(Generic[T]):
    value: T
    link: int = 0  # prev_id ^ next_id (0 represents null)


class XorLinkedList(Generic[T]):
    """XOR doubly-linked list (npx = prev ^ next) supporting bidirectional traversal & O(1) reverse."""

    def __init__(self) -> None:
        self._nodes: dict[int, _Node[T]] = {}
        self._next_id = 1
        self._head = 0
        self._tail = 0
        self._size = 0

    def __len__(self) -> int:
        return self._size

    @property
    def size(self) -> int:
        return self._size

    @property
    def empty(self) -> bool:
        return self._size == 0

    def _alloc(self, value: T, link: int = 0) -> int:
        nid = self._next_id
        self._next_id += 1
        self._nodes[nid] = _Node(value=value, link=link)
        return nid

    def push_front(self, value: T) -> None:
        nid = self._alloc(value, self._head)
        if self._head != 0:
            self._nodes[self._head].link ^= nid
        else:
            self._tail = nid
        self._head = nid
        self._size += 1

    def push_back(self, value: T) -> None:
        nid = self._alloc(value, self._tail)
        if self._tail != 0:
            self._nodes[self._tail].link ^= nid
        else:
            self._head = nid
        self._tail = nid
        self._size += 1

    def pop_front(self) -> T:
        if self._head == 0:
            raise IndexError("XorLinkedList is empty")
        old_id = self._head
        old_node = self._nodes.pop(old_id)
        nxt = old_node.link
        if nxt != 0:
            self._nodes[nxt].link ^= old_id
            self._head = nxt
        else:
            self._head = 0
            self._tail = 0
        self._size -= 1
        return old_node.value

    def pop_back(self) -> T:
        if self._tail == 0:
            raise IndexError("XorLinkedList is empty")
        old_id = self._tail
        old_node = self._nodes.pop(old_id)
        prev = old_node.link
        if prev != 0:
            self._nodes[prev].link ^= old_id
            self._tail = prev
        else:
            self._head = 0
            self._tail = 0
        self._size -= 1
        return old_node.value

    def insert(self, pos: int, value: T) -> None:
        if not (0 <= pos <= self._size):
            raise IndexError("XorLinkedList insert position out of range")
        if pos == 0:
            self.push_front(value)
            return
        if pos == self._size:
            self.push_back(value)
            return
        prev_id = 0
        curr_id = self._head
        for _ in range(pos):
            nxt_id = prev_id ^ self._nodes[curr_id].link
            prev_id, curr_id = curr_id, nxt_id
        nid = self._alloc(value, prev_id ^ curr_id)
        self._nodes[prev_id].link = (self._nodes[prev_id].link ^ curr_id) ^ nid
        self._nodes[curr_id].link = (self._nodes[curr_id].link ^ prev_id) ^ nid
        self._size += 1

    def erase(self, pos: int) -> T:
        if not (0 <= pos < self._size):
            raise IndexError("XorLinkedList erase position out of range")
        if pos == 0:
            return self.pop_front()
        if pos == self._size - 1:
            return self.pop_back()
        prev_id = 0
        curr_id = self._head
        for _ in range(pos):
            nxt_id = prev_id ^ self._nodes[curr_id].link
            prev_id, curr_id = curr_id, nxt_id
        curr = self._nodes.pop(curr_id)
        nxt_id = prev_id ^ curr.link
        self._nodes[prev_id].link = (self._nodes[prev_id].link ^ curr_id) ^ nxt_id
        self._nodes[nxt_id].link = (self._nodes[nxt_id].link ^ curr_id) ^ prev_id
        self._size -= 1
        return curr.value

    def reverse(self) -> None:
        """O(1) reversal by swapping head and tail endpoints."""
        self._head, self._tail = self._tail, self._head

    def front(self) -> T:
        if self._head == 0:
            raise IndexError("XorLinkedList is empty")
        return self._nodes[self._head].value

    def back(self) -> T:
        if self._tail == 0:
            raise IndexError("XorLinkedList is empty")
        return self._nodes[self._tail].value

    def clear(self) -> None:
        self._nodes.clear()
        self._head = 0
        self._tail = 0
        self._size = 0

    def __iter__(self) -> Iterator[T]:
        prev_id = 0
        curr_id = self._head
        while curr_id != 0:
            node = self._nodes[curr_id]
            yield node.value
            nxt_id = prev_id ^ node.link
            prev_id, curr_id = curr_id, nxt_id

    def __reversed__(self) -> Iterator[T]:
        next_id = 0
        curr_id = self._tail
        while curr_id != 0:
            node = self._nodes[curr_id]
            yield node.value
            prev_id = next_id ^ node.link
            next_id, curr_id = curr_id, prev_id

    def to_list(self) -> list[T]:
        return list(self)
