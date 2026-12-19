"""Self-balancing Red-Black Tree with O(log n) insert, remove, search, and invariant checks."""

from __future__ import annotations

from collections import deque
from dataclasses import dataclass
from enum import Enum
from typing import Generic, Optional, TypeVar

T = TypeVar("T")


class Color(Enum):
    RED = 0
    BLACK = 1


@dataclass
class _Node(Generic[T]):
    value: T
    color: Color = Color.RED
    parent: Optional[_Node[T]] = None
    left: Optional[_Node[T]] = None
    right: Optional[_Node[T]] = None


class RBTree(Generic[T]):
    """CLRS Red-Black Tree with None black leaves and full delete fixup."""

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
    def black_height(self) -> int:
        bh = 0
        curr = self._root
        while curr is not None:
            if curr.color == Color.BLACK:
                bh += 1
            curr = curr.left
        return bh

    def clear(self) -> None:
        self._root = None
        self._size = 0

    @staticmethod
    def _is_red(node: Optional[_Node[T]]) -> bool:
        return node is not None and node.color == Color.RED

    @staticmethod
    def _is_black(node: Optional[_Node[T]]) -> bool:
        return node is None or node.color == Color.BLACK

    @staticmethod
    def _leftmost(node: _Node[T]) -> _Node[T]:
        while node.left is not None:
            node = node.left
        return node

    def _find_node(self, value: T) -> Optional[_Node[T]]:
        curr = self._root
        while curr is not None:
            if value < curr.value:  # type: ignore[operator]
                curr = curr.left
            elif curr.value < value:  # type: ignore[operator]
                curr = curr.right
            else:
                return curr
        return None

    def _transplant(self, u: _Node[T], v: Optional[_Node[T]]) -> None:
        if u.parent is None:
            self._root = v
        elif u is u.parent.left:
            u.parent.left = v
        else:
            u.parent.right = v
        if v is not None:
            v.parent = u.parent

    def _rotate_left(self, x: _Node[T]) -> None:
        y = x.right
        assert y is not None
        x.right = y.left
        if y.left is not None:
            y.left.parent = x
        y.parent = x.parent
        if x.parent is None:
            self._root = y
        elif x is x.parent.left:
            x.parent.left = y
        else:
            x.parent.right = y
        y.left = x
        x.parent = y

    def _rotate_right(self, y: _Node[T]) -> None:
        x = y.left
        assert x is not None
        y.left = x.right
        if x.right is not None:
            x.right.parent = y
        x.parent = y.parent
        if y.parent is None:
            self._root = x
        elif y is y.parent.left:
            y.parent.left = x
        else:
            y.parent.right = x
        x.right = y
        y.parent = x

    def insert(self, value: T) -> bool:
        parent: Optional[_Node[T]] = None
        curr = self._root
        while curr is not None:
            parent = curr
            if value < curr.value:  # type: ignore[operator]
                curr = curr.left
            elif curr.value < value:  # type: ignore[operator]
                curr = curr.right
            else:
                return False

        z = _Node(value=value, color=Color.RED, parent=parent)
        if parent is None:
            self._root = z
        elif value < parent.value:  # type: ignore[operator]
            parent.left = z
        else:
            parent.right = z
        self._size += 1
        self._insert_fixup(z)
        return True

    def _insert_fixup(self, z: _Node[T]) -> None:
        while z.parent is not None and z.parent.color == Color.RED:
            p = z.parent
            gp = p.parent
            assert gp is not None
            if p is gp.left:
                uncle = gp.right
                if self._is_red(uncle):
                    p.color = Color.BLACK
                    assert uncle is not None
                    uncle.color = Color.BLACK
                    gp.color = Color.RED
                    z = gp
                else:
                    if z is p.right:
                        z = p
                        self._rotate_left(z)
                        assert z.parent is not None
                        p = z.parent
                        assert p.parent is not None
                        gp = p.parent
                    p.color = Color.BLACK
                    gp.color = Color.RED
                    self._rotate_right(gp)
            else:
                uncle = gp.left
                if self._is_red(uncle):
                    p.color = Color.BLACK
                    assert uncle is not None
                    uncle.color = Color.BLACK
                    gp.color = Color.RED
                    z = gp
                else:
                    if z is p.left:
                        z = p
                        self._rotate_right(z)
                        assert z.parent is not None
                        p = z.parent
                        assert p.parent is not None
                        gp = p.parent
                    p.color = Color.BLACK
                    gp.color = Color.RED
                    self._rotate_left(gp)
        assert self._root is not None
        self._root.color = Color.BLACK

    def remove(self, value: T) -> bool:
        z = self._find_node(value)
        if z is None:
            return False

        y_orig_color = z.color
        if z.left is None:
            x = z.right
            x_parent = z.parent
            self._transplant(z, z.right)
        elif z.right is None:
            x = z.left
            x_parent = z.parent
            self._transplant(z, z.left)
        else:
            y = self._leftmost(z.right)
            y_orig_color = y.color
            x = y.right
            if y.parent is z:
                x_parent = y
            else:
                x_parent = y.parent
                self._transplant(y, y.right)
                y.right = z.right
                assert y.right is not None
                y.right.parent = y
            self._transplant(z, y)
            y.left = z.left
            assert y.left is not None
            y.left.parent = y
            y.color = z.color

        self._size -= 1
        if y_orig_color == Color.BLACK:
            self._remove_fixup(x, x_parent)
        return True

    def _remove_fixup(self, x: Optional[_Node[T]], parent: Optional[_Node[T]]) -> None:
        while x is not self._root and self._is_black(x):
            assert parent is not None
            if x is parent.left:
                w = parent.right
                if self._is_red(w):
                    assert w is not None
                    w.color = Color.BLACK
                    parent.color = Color.RED
                    self._rotate_left(parent)
                    w = parent.right
                if w is None:
                    x = parent
                    parent = x.parent
                elif self._is_black(w.left) and self._is_black(w.right):
                    w.color = Color.RED
                    x = parent
                    parent = x.parent
                else:
                    if self._is_black(w.right):
                        if w.left is not None:
                            w.left.color = Color.BLACK
                        w.color = Color.RED
                        self._rotate_right(w)
                        w = parent.right
                        assert w is not None
                    w.color = parent.color
                    parent.color = Color.BLACK
                    if w.right is not None:
                        w.right.color = Color.BLACK
                    self._rotate_left(parent)
                    x = self._root
                    break
            else:
                w = parent.left
                if self._is_red(w):
                    assert w is not None
                    w.color = Color.BLACK
                    parent.color = Color.RED
                    self._rotate_right(parent)
                    w = parent.left
                if w is None:
                    x = parent
                    parent = x.parent
                elif self._is_black(w.right) and self._is_black(w.left):
                    w.color = Color.RED
                    x = parent
                    parent = x.parent
                else:
                    if self._is_black(w.left):
                        if w.right is not None:
                            w.right.color = Color.BLACK
                        w.color = Color.RED
                        self._rotate_left(w)
                        w = parent.left
                        assert w is not None
                    w.color = parent.color
                    parent.color = Color.BLACK
                    if w.left is not None:
                        w.left.color = Color.BLACK
                    self._rotate_right(parent)
                    x = self._root
                    break
        if x is not None:
            x.color = Color.BLACK

    def contains(self, value: T) -> bool:
        return self._find_node(value) is not None

    def min_value(self) -> T:
        if self._root is None:
            raise ValueError("RBTree is empty")
        return self._leftmost(self._root).value

    def max_value(self) -> T:
        if self._root is None:
            raise ValueError("RBTree is empty")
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
        if self._root is None:
            return self._size == 0
        if self._root.color != Color.BLACK or self._root.parent is not None:
            return False
        counted = 0

        def _check(
            node: Optional[_Node[T]],
            expected_parent: Optional[_Node[T]],
            lo: Optional[T],
            hi: Optional[T],
        ) -> tuple[bool, int]:
            nonlocal counted
            if node is None:
                return True, 1
            if node.parent is not expected_parent:
                return False, 0
            if lo is not None and not (lo < node.value):  # type: ignore[operator]
                return False, 0
            if hi is not None and not (node.value < hi):  # type: ignore[operator]
                return False, 0
            if node.color == Color.RED and (self._is_red(node.left) or self._is_red(node.right)):
                return False, 0
            counted += 1
            ok_l, bhl = _check(node.left, node, lo, node.value)
            ok_r, bhr = _check(node.right, node, node.value, hi)
            if not ok_l or not ok_r or bhl != bhr:
                return False, 0
            return True, bhl + (1 if node.color == Color.BLACK else 0)

        ok, _ = _check(self._root, None, None, None)
        return ok and counted == self._size
