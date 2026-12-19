"""Self-balancing AVL Binary Search Tree with O(log n) insert, remove, and search."""

from __future__ import annotations

from collections import deque
from dataclasses import dataclass
from typing import Generic, Optional, TypeVar

T = TypeVar("T")


@dataclass
class _Node(Generic[T]):
    value: T
    height: int = 1
    left: Optional[_Node[T]] = None
    right: Optional[_Node[T]] = None


class AVLTree(Generic[T]):
    """Strict height-balanced BST maintaining |height(left) - height(right)| <= 1."""

    def __init__(self) -> None:
        self._root: Optional[_Node[T]] = None
        self._size: int = 0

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
        return self._height(self._root)

    def clear(self) -> None:
        self._root = None
        self._size = 0

    @staticmethod
    def _height(node: Optional[_Node[T]]) -> int:
        return 0 if node is None else node.height

    @classmethod
    def _update_height(cls, node: _Node[T]) -> None:
        node.height = 1 + max(cls._height(node.left), cls._height(node.right))

    @classmethod
    def _balance_factor(cls, node: Optional[_Node[T]]) -> int:
        if node is None:
            return 0
        return cls._height(node.left) - cls._height(node.right)

    @classmethod
    def _rotate_right(cls, y: _Node[T]) -> _Node[T]:
        x = y.left
        assert x is not None
        y.left = x.right
        cls._update_height(y)
        x.right = y
        cls._update_height(x)
        return x

    @classmethod
    def _rotate_left(cls, x: _Node[T]) -> _Node[T]:
        y = x.right
        assert y is not None
        x.right = y.left
        cls._update_height(x)
        y.left = x
        cls._update_height(y)
        return y

    @classmethod
    def _rebalance(cls, node: _Node[T]) -> _Node[T]:
        cls._update_height(node)
        bf = cls._balance_factor(node)
        if bf > 1:
            if cls._balance_factor(node.left) < 0:
                assert node.left is not None
                node.left = cls._rotate_left(node.left)
            return cls._rotate_right(node)
        if bf < -1:
            if cls._balance_factor(node.right) > 0:
                assert node.right is not None
                node.right = cls._rotate_right(node.right)
            return cls._rotate_left(node)
        return node

    def insert(self, value: T) -> bool:
        inserted = False

        def _ins(node: Optional[_Node[T]]) -> _Node[T]:
            nonlocal inserted
            if node is None:
                inserted = True
                return _Node(value)
            if value < node.value:  # type: ignore[operator]
                node.left = _ins(node.left)
            elif node.value < value:  # type: ignore[operator]
                node.right = _ins(node.right)
            else:
                return node
            return self._rebalance(node) if inserted else node

        self._root = _ins(self._root)
        if inserted:
            self._size += 1
        return inserted

    def remove(self, value: T) -> bool:
        removed = False

        def _extract_min(node: _Node[T]) -> tuple[Optional[_Node[T]], _Node[T]]:
            if node.left is None:
                return node.right, node
            node.left, extracted = _extract_min(node.left)
            return self._rebalance(node), extracted

        def _rem(node: Optional[_Node[T]]) -> Optional[_Node[T]]:
            nonlocal removed
            if node is None:
                return None
            if value < node.value:  # type: ignore[operator]
                node.left = _rem(node.left)
            elif node.value < value:  # type: ignore[operator]
                node.right = _rem(node.right)
            else:
                removed = True
                if node.left is None:
                    return node.right
                if node.right is None:
                    return node.left
                new_right, succ = _extract_min(node.right)
                succ.left = node.left
                succ.right = new_right
                return self._rebalance(succ)
            return self._rebalance(node) if removed else node

        self._root = _rem(self._root)
        if removed:
            self._size -= 1
        return removed

    def contains(self, value: T) -> bool:
        curr = self._root
        while curr is not None:
            if value < curr.value:  # type: ignore[operator]
                curr = curr.left
            elif curr.value < value:  # type: ignore[operator]
                curr = curr.right
            else:
                return True
        return False

    def min_value(self) -> T:
        if self._root is None:
            raise ValueError("AVLTree is empty")
        curr = self._root
        while curr.left is not None:
            curr = curr.left
        return curr.value

    def max_value(self) -> T:
        if self._root is None:
            raise ValueError("AVLTree is empty")
        curr = self._root
        while curr.right is not None:
            curr = curr.right
        return curr.value

    def inorder(self) -> list[T]:
        out: list[T] = []

        def _dfs(node: Optional[_Node[T]]) -> None:
            if node is None:
                return
            _dfs(node.left)
            out.append(node.value)
            _dfs(node.right)

        _dfs(self._root)
        return out

    def preorder(self) -> list[T]:
        out: list[T] = []

        def _dfs(node: Optional[_Node[T]]) -> None:
            if node is None:
                return
            out.append(node.value)
            _dfs(node.left)
            _dfs(node.right)

        _dfs(self._root)
        return out

    def postorder(self) -> list[T]:
        out: list[T] = []

        def _dfs(node: Optional[_Node[T]]) -> None:
            if node is None:
                return
            _dfs(node.left)
            _dfs(node.right)
            out.append(node.value)

        _dfs(self._root)
        return out

    def level_order(self) -> list[T]:
        if self._root is None:
            return []
        out: list[T] = []
        q: deque[_Node[T]] = deque([self._root])
        while q:
            curr = q.popleft()
            out.append(curr.value)
            if curr.left is not None:
                q.append(curr.left)
            if curr.right is not None:
                q.append(curr.right)
        return out

    def verify_invariants(self) -> bool:
        counted = 0

        def _check(node: Optional[_Node[T]], lo: Optional[T], hi: Optional[T]) -> tuple[bool, int]:
            nonlocal counted
            if node is None:
                return True, 0
            if lo is not None and not (lo < node.value):  # type: ignore[operator]
                return False, 0
            if hi is not None and not (node.value < hi):  # type: ignore[operator]
                return False, 0
            counted += 1
            ok_l, hl = _check(node.left, lo, node.value)
            ok_r, hr = _check(node.right, node.value, hi)
            if not ok_l or not ok_r:
                return False, 0
            expected_h = 1 + max(hl, hr)
            if node.height != expected_h or abs(hl - hr) > 1:
                return False, 0
            return True, expected_h

        ok, _ = _check(self._root, None, None)
        return ok and counted == self._size
