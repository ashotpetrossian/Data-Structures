"""Balanced Multi-Way B-Tree (CLRS minimum degree t >= 2) with full insert & delete."""

from __future__ import annotations

from collections import deque
from dataclasses import dataclass, field
from typing import Generic, Optional, TypeVar

T = TypeVar("T")


@dataclass
class _Node(Generic[T]):
    leaf: bool = True
    keys: list[T] = field(default_factory=list)
    children: list[_Node[T]] = field(default_factory=list)


class BTree(Generic[T]):
    """CLRS B-Tree maintaining [t-1, 2t-1] keys per non-root node and uniform leaf depth."""

    def __init__(self, min_degree: int = 2) -> None:
        if min_degree < 2:
            raise ValueError("min_degree t must be >= 2")
        self._t = min_degree
        self._root: Optional[_Node[T]] = None
        self._size = 0

    def __len__(self) -> int:
        return self._size

    def __contains__(self, key: object) -> bool:
        return self.contains(key)  # type: ignore[arg-type]

    @property
    def min_degree(self) -> int:
        return self._t

    @property
    def size(self) -> int:
        return self._size

    @property
    def empty(self) -> bool:
        return self._size == 0

    @property
    def height(self) -> int:
        h = 0
        curr = self._root
        while curr is not None:
            h += 1
            curr = None if curr.leaf else curr.children[0]
        return h

    def clear(self) -> None:
        self._root = None
        self._size = 0

    def contains(self, key: T) -> bool:
        curr = self._root
        while curr is not None:
            i = 0
            while i < len(curr.keys) and curr.keys[i] < key:  # type: ignore[operator]
                i += 1
            if i < len(curr.keys) and not (key < curr.keys[i]):  # type: ignore[operator]
                return True
            if curr.leaf:
                return False
            curr = curr.children[i]
        return False

    def _split_child(self, parent: _Node[T], idx: int) -> None:
        t = self._t
        y = parent.children[idx]
        z: _Node[T] = _Node(leaf=y.leaf)
        median = y.keys[t - 1]
        z.keys = y.keys[t:]
        y.keys = y.keys[: t - 1]
        if not y.leaf:
            z.children = y.children[t:]
            y.children = y.children[:t]
        parent.children.insert(idx + 1, z)
        parent.keys.insert(idx, median)

    def _insert_non_full(self, node: _Node[T], key: T) -> None:
        if node.leaf:
            i = 0
            while i < len(node.keys) and node.keys[i] < key:  # type: ignore[operator]
                i += 1
            node.keys.insert(i, key)
            return
        i = 0
        while i < len(node.keys) and node.keys[i] < key:  # type: ignore[operator]
            i += 1
        if len(node.children[i].keys) == 2 * self._t - 1:
            self._split_child(node, i)
            if node.keys[i] < key:  # type: ignore[operator]
                i += 1
        self._insert_non_full(node.children[i], key)

    def insert(self, key: T) -> bool:
        if self.contains(key):
            return False
        if self._root is None:
            self._root = _Node(leaf=True, keys=[key])
            self._size = 1
            return True
        if len(self._root.keys) == 2 * self._t - 1:
            new_root: _Node[T] = _Node(leaf=False, children=[self._root])
            self._split_child(new_root, 0)
            self._root = new_root
        self._insert_non_full(self._root, key)
        self._size += 1
        return True

    @staticmethod
    def _get_predecessor(node: _Node[T]) -> T:
        curr = node
        while not curr.leaf:
            curr = curr.children[-1]
        return curr.keys[-1]

    @staticmethod
    def _get_successor(node: _Node[T]) -> T:
        curr = node
        while not curr.leaf:
            curr = curr.children[0]
        return curr.keys[0]

    @staticmethod
    def _borrow_from_prev(node: _Node[T], idx: int) -> None:
        child = node.children[idx]
        sibling = node.children[idx - 1]
        child.keys.insert(0, node.keys[idx - 1])
        if not child.leaf:
            child.children.insert(0, sibling.children.pop())
        node.keys[idx - 1] = sibling.keys.pop()

    @staticmethod
    def _borrow_from_next(node: _Node[T], idx: int) -> None:
        child = node.children[idx]
        sibling = node.children[idx + 1]
        child.keys.append(node.keys[idx])
        if not child.leaf:
            child.children.append(sibling.children.pop(0))
        node.keys[idx] = sibling.keys.pop(0)

    @staticmethod
    def _merge_children(node: _Node[T], idx: int) -> None:
        left = node.children[idx]
        right = node.children.pop(idx + 1)
        left.keys.append(node.keys.pop(idx))
        left.keys.extend(right.keys)
        if not left.leaf:
            left.children.extend(right.children)

    def _fill_child(self, node: _Node[T], idx: int) -> None:
        if idx > 0 and len(node.children[idx - 1].keys) >= self._t:
            self._borrow_from_prev(node, idx)
        elif idx + 1 < len(node.children) and len(node.children[idx + 1].keys) >= self._t:
            self._borrow_from_next(node, idx)
        elif idx + 1 < len(node.children):
            self._merge_children(node, idx)
        else:
            self._merge_children(node, idx - 1)

    def _remove_from_node(self, node: _Node[T], key: T) -> None:
        idx = 0
        while idx < len(node.keys) and node.keys[idx] < key:  # type: ignore[operator]
            idx += 1

        if idx < len(node.keys) and not (key < node.keys[idx]):  # type: ignore[operator]
            if node.leaf:
                node.keys.pop(idx)
                return
            if len(node.children[idx].keys) >= self._t:
                pred = self._get_predecessor(node.children[idx])
                node.keys[idx] = pred
                self._remove_from_node(node.children[idx], pred)
            elif len(node.children[idx + 1].keys) >= self._t:
                succ = self._get_successor(node.children[idx + 1])
                node.keys[idx] = succ
                self._remove_from_node(node.children[idx + 1], succ)
            else:
                self._merge_children(node, idx)
                self._remove_from_node(node.children[idx], key)
            return

        if node.leaf:
            return

        was_last = idx == len(node.keys)
        if len(node.children[idx].keys) < self._t:
            self._fill_child(node, idx)
        if was_last and idx > len(node.keys):
            self._remove_from_node(node.children[idx - 1], key)
        else:
            self._remove_from_node(node.children[idx], key)

    def remove(self, key: T) -> bool:
        if self._root is None or not self.contains(key):
            return False
        self._remove_from_node(self._root, key)
        if not self._root.keys:
            self._root = None if self._root.leaf else self._root.children[0]
        self._size -= 1
        return True

    def inorder(self) -> list[T]:
        out: list[T] = []

        def _dfs(node: Optional[_Node[T]]) -> None:
            if node is None:
                return
            for i, k in enumerate(node.keys):
                if not node.leaf:
                    _dfs(node.children[i])
                out.append(k)
            if not node.leaf:
                _dfs(node.children[-1])

        _dfs(self._root)
        return out

    def level_order_nodes(self) -> list[list[T]]:
        if self._root is None:
            return []
        out: list[list[T]] = []
        q: deque[_Node[T]] = deque([self._root])
        while q:
            curr = q.popleft()
            out.append(list(curr.keys))
            if not curr.leaf:
                q.extend(curr.children)
        return out

    def verify_invariants(self) -> bool:
        if self._t < 2:
            return False
        if self._root is None:
            return self._size == 0
        counted = 0
        leaf_depth: Optional[int] = None

        def _check(node: _Node[T], is_root: bool, depth: int, lo: Optional[T], hi: Optional[T]) -> bool:
            nonlocal counted, leaf_depth
            if len(node.keys) > 2 * self._t - 1:
                return False
            if is_root:
                if not node.keys:
                    return False
            elif len(node.keys) < self._t - 1:
                return False
            for i, k in enumerate(node.keys):
                if lo is not None and not (lo < k):  # type: ignore[operator]
                    return False
                if hi is not None and not (k < hi):  # type: ignore[operator]
                    return False
                if i > 0 and not (node.keys[i - 1] < k):  # type: ignore[operator]
                    return False
            counted += len(node.keys)
            if node.leaf:
                if node.children:
                    return False
                if leaf_depth is None:
                    leaf_depth = depth
                elif depth != leaf_depth:
                    return False
                return True
            if len(node.children) != len(node.keys) + 1:
                return False
            for i, ch in enumerate(node.children):
                c_lo = lo if i == 0 else node.keys[i - 1]
                c_hi = hi if i == len(node.keys) else node.keys[i]
                if not _check(ch, False, depth + 1, c_lo, c_hi):
                    return False
            return True

        return _check(self._root, True, 0, None, None) and counted == self._size
