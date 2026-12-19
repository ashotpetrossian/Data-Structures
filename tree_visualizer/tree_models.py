"""Instrumented AVL, Red-Black, and B-Tree (t=2) models recording step-by-step snapshots."""

from __future__ import annotations

from dataclasses import dataclass, field
from enum import Enum
from typing import Optional, Sequence


@dataclass(frozen=True)
class VisualNode:
    label: str
    badge: str = ""
    style: str = "default"  # default | red | black | active | warn | ok | bnode
    left: Optional[VisualNode] = None
    right: Optional[VisualNode] = None
    children: tuple[VisualNode, ...] = ()


@dataclass(frozen=True)
class StepSnapshot:
    tree_kind: str
    op_label: str
    note: str
    event_tag: str
    root: Optional[VisualNode]
    node_count: int
    height: int
    rotations: int
    recolors: int
    splits_or_merges: int
    invariant_ok: bool
    extra_metric: str


# ---------------------------------------------------------------------------
# 1. Instrumented AVL Tree
# ---------------------------------------------------------------------------

@dataclass
class _AVLNode:
    value: int
    height: int = 1
    left: Optional[_AVLNode] = None
    right: Optional[_AVLNode] = None


class RecordedAVL:
    def __init__(self) -> None:
        self._root: Optional[_AVLNode] = None
        self._size = 0
        self.rotations = 0
        self.steps: list[StepSnapshot] = []
        self._record("Init", "Empty AVL Tree (|BF| <= 1 at every node).", "init")

    @staticmethod
    def _h(n: Optional[_AVLNode]) -> int:
        return 0 if n is None else n.height

    @classmethod
    def _upd(cls, n: _AVLNode) -> None:
        n.height = 1 + max(cls._h(n.left), cls._h(n.right))

    @classmethod
    def _bf(cls, n: Optional[_AVLNode]) -> int:
        return 0 if n is None else cls._h(n.left) - cls._h(n.right)

    def _verify(self) -> bool:
        counted = 0

        def _chk(n: Optional[_AVLNode], lo: Optional[int], hi: Optional[int]) -> tuple[bool, int]:
            nonlocal counted
            if n is None:
                return True, 0
            if (lo is not None and n.value <= lo) or (hi is not None and n.value >= hi):
                return False, 0
            counted += 1
            ok_l, hl = _chk(n.left, lo, n.value)
            ok_r, hr = _chk(n.right, n.value, hi)
            if not ok_l or not ok_r:
                return False, 0
            eh = 1 + max(hl, hr)
            return (n.height == eh and abs(hl - hr) <= 1), eh

        ok, _ = _chk(self._root, None, None)
        return ok and counted == self._size

    def _snapshot(
        self,
        n: Optional[_AVLNode],
        active: set[int],
        warn: set[int],
        ok_nodes: set[int],
    ) -> Optional[VisualNode]:
        if n is None:
            return None
        bf = self._bf(n)
        if n.value in warn or abs(bf) > 1:
            style = "warn"
        elif n.value in ok_nodes:
            style = "ok"
        elif n.value in active:
            style = "active"
        else:
            style = "default"
        return VisualNode(
            label=str(n.value),
            badge=f"BF={bf:+d}" if bf != 0 else "BF=0",
            style=style,
            left=self._snapshot(n.left, active, warn, ok_nodes),
            right=self._snapshot(n.right, active, warn, ok_nodes),
        )

    def _record(
        self,
        op_label: str,
        note: str,
        event_tag: str,
        active: set[int] | None = None,
        warn: set[int] | None = None,
        ok_nodes: set[int] | None = None,
    ) -> None:
        self.steps.append(
            StepSnapshot(
                tree_kind="AVL",
                op_label=op_label,
                note=note,
                event_tag=event_tag,
                root=self._snapshot(self._root, active or set(), warn or set(), ok_nodes or set()),
                node_count=self._size,
                height=self._h(self._root),
                rotations=self.rotations,
                recolors=0,
                splits_or_merges=0,
                invariant_ok=self._verify(),
                extra_metric=f"height={self._h(self._root)}, |BF|<=1",
            )
        )

    def _rot_right(self, y: _AVLNode) -> _AVLNode:
        x = y.left
        assert x is not None
        y.left = x.right
        self._upd(y)
        x.right = y
        self._upd(x)
        self.rotations += 1
        return x

    def _rot_left(self, x: _AVLNode) -> _AVLNode:
        y = x.right
        assert y is not None
        x.right = y.left
        self._upd(x)
        y.left = x
        self._upd(y)
        self.rotations += 1
        return y

    def _rebalance(self, node: _AVLNode, events: list[str]) -> _AVLNode:
        self._upd(node)
        bf = self._bf(node)
        if bf > 1:
            assert node.left is not None
            if self._bf(node.left) < 0:
                events.append(f"LR Double Rotation at {node.value}")
                node.left = self._rot_left(node.left)
                return self._rot_right(node)
            events.append(f"LL Right Rotation at {node.value}")
            return self._rot_right(node)
        if bf < -1:
            assert node.right is not None
            if self._bf(node.right) > 0:
                events.append(f"RL Double Rotation at {node.value}")
                node.right = self._rot_right(node.right)
                return self._rot_left(node)
            events.append(f"RR Left Rotation at {node.value}")
            return self._rot_left(node)
        return node

    def inorder(self) -> list[int]:
        out: list[int] = []

        def _walk(n: Optional[_AVLNode]) -> None:
            if n is not None:
                _walk(n.left)
                out.append(n.value)
                _walk(n.right)

        _walk(self._root)
        return out

    def apply(self, op: str, key: int) -> None:
        if op == "insert":
            self.insert(key)
        elif op == "delete":
            self.delete(key)
        elif op == "search":
            self.search(key)
        else:
            raise ValueError(f"Unknown AVL operation: {op!r}")

    def insert(self, key: int) -> bool:
        op = f"Insert {key}"
        inserted = False
        rot_events: list[str] = []

        def _ins(n: Optional[_AVLNode]) -> _AVLNode:
            nonlocal inserted
            if n is None:
                inserted = True
                return _AVLNode(key)
            if key < n.value:
                n.left = _ins(n.left)
            elif key > n.value:
                n.right = _ins(n.right)
            else:
                return n
            return self._rebalance(n, rot_events) if inserted else n

        self._root = _ins(self._root)
        if not inserted:
            self._record(op, f"Key {key} already exists (duplicate ignored).", "duplicate", active={key})
            return False
        self._size += 1
        if rot_events:
            self._record(op, f"Inserted {key} -> {'; '.join(rot_events)} restored |BF| <= 1.", "rotate", ok_nodes={key})
        else:
            self._record(op, f"Inserted {key} (already balanced; 0 rotations).", "insert", active={key})
        return True

    def delete(self, key: int) -> bool:
        op = f"Delete {key}"
        removed = False
        rot_events: list[str] = []

        def _extract_min(n: _AVLNode) -> tuple[Optional[_AVLNode], _AVLNode]:
            if n.left is None:
                return n.right, n
            n.left, ext = _extract_min(n.left)
            return self._rebalance(n, rot_events), ext

        def _rem(n: Optional[_AVLNode]) -> Optional[_AVLNode]:
            nonlocal removed
            if n is None:
                return None
            if key < n.value:
                n.left = _rem(n.left)
            elif key > n.value:
                n.right = _rem(n.right)
            else:
                removed = True
                if n.left is None:
                    return n.right
                if n.right is None:
                    return n.left
                new_r, succ = _extract_min(n.right)
                succ.left = n.left
                succ.right = new_r
                return self._rebalance(succ, rot_events)
            return self._rebalance(n, rot_events) if removed else n

        self._root = _rem(self._root)
        if not removed:
            self._record(op, f"Key {key} not found in AVL Tree.", "missing")
            return False
        self._size -= 1
        if rot_events:
            self._record(op, f"Deleted {key} -> {'; '.join(rot_events)}.", "rotate")
        else:
            self._record(op, f"Deleted {key} (balanced; 0 rotations).", "delete")
        return True

    def search(self, key: int) -> bool:
        op = f"Search {key}"
        path: set[int] = set()
        curr = self._root
        while curr is not None:
            path.add(curr.value)
            if key < curr.value:
                curr = curr.left
            elif key > curr.value:
                curr = curr.right
            else:
                self._record(op, f"Found {key} in {len(path)} comparisons.", "found", active=path, ok_nodes={key})
                return True
        self._record(op, f"Key {key} not found after {len(path)} comparisons.", "missing", active=path)
        return False


# ---------------------------------------------------------------------------
# 2. Instrumented Red-Black Tree
# ---------------------------------------------------------------------------

class _RBColor(Enum):
    RED = 0
    BLACK = 1


@dataclass
class _RBNode:
    value: int
    color: _RBColor = _RBColor.RED
    parent: Optional[_RBNode] = None
    left: Optional[_RBNode] = None
    right: Optional[_RBNode] = None


class RecordedRB:
    def __init__(self) -> None:
        self._root: Optional[_RBNode] = None
        self._size = 0
        self.rotations = 0
        self.recolors = 0
        self.steps: list[StepSnapshot] = []
        self._record("Init", "Empty Red-Black Tree (root Black, uniform black-height).", "init")

    @staticmethod
    def _is_red(n: Optional[_RBNode]) -> bool:
        return n is not None and n.color == _RBColor.RED

    @staticmethod
    def _is_black(n: Optional[_RBNode]) -> bool:
        return n is None or n.color == _RBColor.BLACK

    def _height(self, n: Optional[_RBNode]) -> int:
        return 0 if n is None else 1 + max(self._height(n.left), self._height(n.right))

    def _bh(self) -> int:
        bh = 0
        curr = self._root
        while curr is not None:
            if curr.color == _RBColor.BLACK:
                bh += 1
            curr = curr.left
        return bh

    def _verify(self) -> bool:
        if self._root is None:
            return self._size == 0
        if self._root.color != _RBColor.BLACK or self._root.parent is not None:
            return False
        counted = 0

        def _chk(n: Optional[_RBNode], parent: Optional[_RBNode], lo: Optional[int], hi: Optional[int]) -> tuple[bool, int]:
            nonlocal counted
            if n is None:
                return True, 1
            if n.parent is not parent:
                return False, 0
            if (lo is not None and n.value <= lo) or (hi is not None and n.value >= hi):
                return False, 0
            if n.color == _RBColor.RED and (self._is_red(n.left) or self._is_red(n.right)):
                return False, 0
            counted += 1
            ok_l, bhl = _chk(n.left, n, lo, n.value)
            ok_r, bhr = _chk(n.right, n, n.value, hi)
            if not ok_l or not ok_r or bhl != bhr:
                return False, 0
            return True, bhl + (1 if n.color == _RBColor.BLACK else 0)

        ok, _ = _chk(self._root, None, None, None)
        return ok and counted == self._size

    def _snapshot(self, n: Optional[_RBNode], active: set[int], ok_nodes: set[int]) -> Optional[VisualNode]:
        if n is None:
            return None
        base_style = "red" if n.color == _RBColor.RED else "black"
        badge = "R" if n.color == _RBColor.RED else "B"
        if n.value in ok_nodes:
            badge += "*"
        elif n.value in active:
            badge += "+"
        return VisualNode(
            label=str(n.value),
            badge=badge,
            style=base_style,
            left=self._snapshot(n.left, active, ok_nodes),
            right=self._snapshot(n.right, active, ok_nodes),
        )

    def _record(
        self,
        op_label: str,
        note: str,
        event_tag: str,
        active: set[int] | None = None,
        ok_nodes: set[int] | None = None,
    ) -> None:
        h = self._height(self._root)
        bh = self._bh()
        self.steps.append(
            StepSnapshot(
                tree_kind="RB",
                op_label=op_label,
                note=note,
                event_tag=event_tag,
                root=self._snapshot(self._root, active or set(), ok_nodes or set()),
                node_count=self._size,
                height=h,
                rotations=self.rotations,
                recolors=self.recolors,
                splits_or_merges=0,
                invariant_ok=self._verify(),
                extra_metric=f"height={h}, bh={bh}",
            )
        )

    def _rot_left(self, x: _RBNode) -> None:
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
        self.rotations += 1

    def _rot_right(self, y: _RBNode) -> None:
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
        self.rotations += 1

    def _transplant(self, u: _RBNode, v: Optional[_RBNode]) -> None:
        if u.parent is None:
            self._root = v
        elif u is u.parent.left:
            u.parent.left = v
        else:
            u.parent.right = v
        if v is not None:
            v.parent = u.parent

    def _set_color(self, node: Optional[_RBNode], color: _RBColor) -> None:
        if node is not None and node.color != color:
            node.color = color
            self.recolors += 1

    def inorder(self) -> list[int]:
        out: list[int] = []

        def _walk(n: Optional[_RBNode]) -> None:
            if n is not None:
                _walk(n.left)
                out.append(n.value)
                _walk(n.right)

        _walk(self._root)
        return out

    def apply(self, op: str, key: int) -> None:
        if op == "insert":
            self.insert(key)
        elif op == "delete":
            self.delete(key)
        elif op == "search":
            self.search(key)
        else:
            raise ValueError(f"Unknown RB operation: {op!r}")

    def insert(self, key: int) -> bool:
        op = f"Insert {key}"
        parent: Optional[_RBNode] = None
        curr = self._root
        while curr is not None:
            parent = curr
            if key < curr.value:
                curr = curr.left
            elif key > curr.value:
                curr = curr.right
            else:
                self._record(op, f"Key {key} already exists (duplicate ignored).", "duplicate", active={key})
                return False

        z = _RBNode(key, _RBColor.RED, parent)
        if parent is None:
            self._root = z
        elif key < parent.value:
            parent.left = z
        else:
            parent.right = z
        self._size += 1

        events: list[str] = []
        while z.parent is not None and z.parent.color == _RBColor.RED:
            p = z.parent
            gp = p.parent
            assert gp is not None
            if p is gp.left:
                u = gp.right
                if self._is_red(u):
                    self._set_color(p, _RBColor.BLACK)
                    self._set_color(u, _RBColor.BLACK)
                    self._set_color(gp, _RBColor.RED)
                    events.append(f"Case 1 Red-Uncle recolor at {gp.value}")
                    z = gp
                else:
                    if z is p.right:
                        z = p
                        self._rot_left(z)
                        assert z.parent is not None and z.parent.parent is not None
                        p = z.parent
                        gp = p.parent
                        events.append(f"Case 2 Left-Rotate({z.value})")
                    self._set_color(p, _RBColor.BLACK)
                    self._set_color(gp, _RBColor.RED)
                    self._rot_right(gp)
                    events.append(f"Case 3 Right-Rotate({gp.value}) + recolor")
            else:
                u = gp.left
                if self._is_red(u):
                    self._set_color(p, _RBColor.BLACK)
                    self._set_color(u, _RBColor.BLACK)
                    self._set_color(gp, _RBColor.RED)
                    events.append(f"Case 1 Red-Uncle recolor at {gp.value}")
                    z = gp
                else:
                    if z is p.left:
                        z = p
                        self._rot_right(z)
                        assert z.parent is not None and z.parent.parent is not None
                        p = z.parent
                        gp = p.parent
                        events.append(f"Case 2 Right-Rotate({z.value})")
                    self._set_color(p, _RBColor.BLACK)
                    self._set_color(gp, _RBColor.RED)
                    self._rot_left(gp)
                    events.append(f"Case 3 Left-Rotate({gp.value}) + recolor")
        assert self._root is not None
        self._set_color(self._root, _RBColor.BLACK)

        if events:
            tag = "rotate" if any("Rotate" in e for e in events) else "recolor"
            self._record(op, f"Inserted {key} -> {'; '.join(events)}.", tag, ok_nodes={key})
        else:
            self._record(op, f"Inserted {key} (no fixup needed; bh={self._bh()}).", "insert", active={key})
        return True

    def delete(self, key: int) -> bool:
        op = f"Delete {key}"
        z = self._root
        while z is not None:
            if key < z.value:
                z = z.left
            elif key > z.value:
                z = z.right
            else:
                break
        if z is None:
            self._record(op, f"Key {key} not found in Red-Black Tree.", "missing")
            return False

        y_orig = z.color
        if z.left is None:
            x, x_parent = z.right, z.parent
            self._transplant(z, z.right)
        elif z.right is None:
            x, x_parent = z.left, z.parent
            self._transplant(z, z.left)
        else:
            y = z.right
            while y.left is not None:
                y = y.left
            y_orig = y.color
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
        rot_before, rec_before = self.rotations, self.recolors
        if y_orig == _RBColor.BLACK:
            self._remove_fixup(x, x_parent)

        d_rot = self.rotations - rot_before
        d_rec = self.recolors - rec_before
        if d_rot > 0:
            self._record(op, f"Deleted {key} -> RB fixup ({d_rot} rot, {d_rec} recolor, bh={self._bh()}).", "rotate")
        elif d_rec > 0:
            self._record(op, f"Deleted {key} -> RB recolor fixup ({d_rec} recolors, bh={self._bh()}).", "recolor")
        else:
            self._record(op, f"Deleted {key} cleanly (bh={self._bh()}).", "delete")
        return True

    def _remove_fixup(self, x: Optional[_RBNode], parent: Optional[_RBNode]) -> None:
        while x is not self._root and self._is_black(x):
            assert parent is not None
            if x is parent.left:
                w = parent.right
                if self._is_red(w):
                    assert w is not None
                    self._set_color(w, _RBColor.BLACK)
                    self._set_color(parent, _RBColor.RED)
                    self._rot_left(parent)
                    w = parent.right
                if w is None:
                    x, parent = parent, parent.parent
                elif self._is_black(w.left) and self._is_black(w.right):
                    self._set_color(w, _RBColor.RED)
                    x, parent = parent, parent.parent
                else:
                    if self._is_black(w.right):
                        self._set_color(w.left, _RBColor.BLACK)
                        self._set_color(w, _RBColor.RED)
                        self._rot_right(w)
                        w = parent.right
                        assert w is not None
                    self._set_color(w, parent.color)
                    self._set_color(parent, _RBColor.BLACK)
                    self._set_color(w.right, _RBColor.BLACK)
                    self._rot_left(parent)
                    x = self._root
                    break
            else:
                w = parent.left
                if self._is_red(w):
                    assert w is not None
                    self._set_color(w, _RBColor.BLACK)
                    self._set_color(parent, _RBColor.RED)
                    self._rot_right(parent)
                    w = parent.left
                if w is None:
                    x, parent = parent, parent.parent
                elif self._is_black(w.right) and self._is_black(w.left):
                    self._set_color(w, _RBColor.RED)
                    x, parent = parent, parent.parent
                else:
                    if self._is_black(w.left):
                        self._set_color(w.right, _RBColor.BLACK)
                        self._set_color(w, _RBColor.RED)
                        self._rot_left(w)
                        w = parent.left
                        assert w is not None
                    self._set_color(w, parent.color)
                    self._set_color(parent, _RBColor.BLACK)
                    self._set_color(w.left, _RBColor.BLACK)
                    self._rot_right(parent)
                    x = self._root
                    break
        self._set_color(x, _RBColor.BLACK)

    def search(self, key: int) -> bool:
        op = f"Search {key}"
        path: set[int] = set()
        curr = self._root
        while curr is not None:
            path.add(curr.value)
            if key < curr.value:
                curr = curr.left
            elif key > curr.value:
                curr = curr.right
            else:
                self._record(op, f"Found {key} in {len(path)} comparisons.", "found", active=path, ok_nodes={key})
                return True
        self._record(op, f"Key {key} not found after {len(path)} comparisons.", "missing", active=path)
        return False


# ---------------------------------------------------------------------------
# 3. Instrumented B-Tree (t = 2, max 3 keys/node)
# ---------------------------------------------------------------------------

@dataclass
class _BTNode:
    leaf: bool = True
    keys: list[int] = field(default_factory=list)
    children: list[_BTNode] = field(default_factory=list)


class RecordedBTree:
    def __init__(self, min_degree: int = 2) -> None:
        if isinstance(min_degree, bool) or not isinstance(min_degree, int):
            raise TypeError("B-Tree min_degree must be an integer >= 2")
        if min_degree < 2:
            raise ValueError("B-Tree min_degree must be >= 2")
        self._t = min_degree
        self._root: Optional[_BTNode] = None
        self._size = 0
        self.splits_or_merges = 0
        self.steps: list[StepSnapshot] = []
        self._record("Init", f"Empty B-Tree (t={min_degree}, 1..{2 * min_degree - 1} keys/page).", "init")

    def _height(self) -> int:
        h = 0
        curr = self._root
        while curr is not None:
            h += 1
            curr = None if curr.leaf else curr.children[0]
        return h

    def _contains(self, key: int) -> bool:
        curr = self._root
        while curr is not None:
            i = 0
            while i < len(curr.keys) and curr.keys[i] < key:
                i += 1
            if i < len(curr.keys) and curr.keys[i] == key:
                return True
            if curr.leaf:
                return False
            curr = curr.children[i]
        return False

    def _verify(self) -> bool:
        if self._root is None:
            return self._size == 0
        counted = 0
        leaf_depth: Optional[int] = None

        def _chk(n: _BTNode, is_root: bool, depth: int, lo: Optional[int], hi: Optional[int]) -> bool:
            nonlocal counted, leaf_depth
            if len(n.keys) > 2 * self._t - 1:
                return False
            if is_root and not n.keys:
                return False
            if not is_root and len(n.keys) < self._t - 1:
                return False
            for i, k in enumerate(n.keys):
                if (lo is not None and k <= lo) or (hi is not None and k >= hi):
                    return False
                if i > 0 and n.keys[i - 1] >= k:
                    return False
            counted += len(n.keys)
            if n.leaf:
                if n.children:
                    return False
                if leaf_depth is None:
                    leaf_depth = depth
                return depth == leaf_depth
            if len(n.children) != len(n.keys) + 1:
                return False
            for i, ch in enumerate(n.children):
                c_lo = lo if i == 0 else n.keys[i - 1]
                c_hi = hi if i == len(n.keys) else n.keys[i]
                if not _chk(ch, False, depth + 1, c_lo, c_hi):
                    return False
            return True

        return _chk(self._root, True, 0, None, None) and counted == self._size

    def _snapshot(self, n: Optional[_BTNode], highlight_key: Optional[int], ok_key: Optional[int]) -> Optional[VisualNode]:
        if n is None:
            return None
        style = "bnode"
        if ok_key is not None and ok_key in n.keys:
            style = "ok"
        elif highlight_key is not None and highlight_key in n.keys:
            style = "active"
        elif len(n.keys) == 2 * self._t - 1:
            style = "warn"
        return VisualNode(
            label=" | ".join(str(k) for k in n.keys),
            badge=f"{len(n.keys)}k",
            style=style,
            children=tuple(self._snapshot(ch, highlight_key, ok_key) for ch in n.children),  # type: ignore[arg-type]
        )

    def _record(
        self,
        op_label: str,
        note: str,
        event_tag: str,
        highlight_key: Optional[int] = None,
        ok_key: Optional[int] = None,
    ) -> None:
        h = self._height()
        self.steps.append(
            StepSnapshot(
                tree_kind="BTree",
                op_label=op_label,
                note=note,
                event_tag=event_tag,
                root=self._snapshot(self._root, highlight_key, ok_key),
                node_count=self._size,
                height=h,
                rotations=0,
                recolors=0,
                splits_or_merges=self.splits_or_merges,
                invariant_ok=self._verify(),
                extra_metric=f"height={h}, t={self._t}",
            )
        )

    def _split_child(self, parent: _BTNode, idx: int, events: list[str]) -> None:
        t = self._t
        y = parent.children[idx]
        z = _BTNode(leaf=y.leaf)
        median = y.keys[t - 1]
        z.keys = y.keys[t:]
        y.keys = y.keys[: t - 1]
        if not y.leaf:
            z.children = y.children[t:]
            y.children = y.children[:t]
        parent.children.insert(idx + 1, z)
        parent.keys.insert(idx, median)
        self.splits_or_merges += 1
        events.append(f"Split promoted median {median}")

    def _insert_non_full(self, node: _BTNode, key: int, events: list[str]) -> None:
        if node.leaf:
            i = 0
            while i < len(node.keys) and node.keys[i] < key:
                i += 1
            node.keys.insert(i, key)
            return
        i = 0
        while i < len(node.keys) and node.keys[i] < key:
            i += 1
        if len(node.children[i].keys) == 2 * self._t - 1:
            self._split_child(node, i, events)
            if node.keys[i] < key:
                i += 1
        self._insert_non_full(node.children[i], key, events)

    def inorder(self) -> list[int]:
        out: list[int] = []

        def _walk(n: Optional[_BTNode]) -> None:
            if n is None:
                return
            for i, k in enumerate(n.keys):
                if not n.leaf:
                    _walk(n.children[i])
                out.append(k)
            if not n.leaf:
                _walk(n.children[-1])

        _walk(self._root)
        return out

    def apply(self, op: str, key: int) -> None:
        if op == "insert":
            self.insert(key)
        elif op == "delete":
            self.delete(key)
        elif op == "search":
            self.search(key)
        else:
            raise ValueError(f"Unknown B-Tree operation: {op!r}")

    def insert(self, key: int) -> bool:
        op = f"Insert {key}"
        if self._contains(key):
            self._record(op, f"Key {key} already exists (duplicate ignored).", "duplicate", highlight_key=key)
            return False
        events: list[str] = []
        if self._root is None:
            self._root = _BTNode(leaf=True, keys=[key])
            self._size = 1
            self._record(op, f"Inserted {key} into root page.", "insert", highlight_key=key)
            return True
        if len(self._root.keys) == 2 * self._t - 1:
            new_root = _BTNode(leaf=False, children=[self._root])
            self._split_child(new_root, 0, events)
            self._root = new_root
        self._insert_non_full(self._root, key, events)
        self._size += 1
        if events:
            self._record(op, f"Inserted {key} -> {'; '.join(events)} (height={self._height()}).", "split", ok_key=key)
        else:
            self._record(op, f"Inserted {key} into existing leaf page (0 splits).", "insert", highlight_key=key)
        return True

    def _merge(self, node: _BTNode, idx: int, events: list[str]) -> None:
        left = node.children[idx]
        right = node.children.pop(idx + 1)
        sep = node.keys.pop(idx)
        left.keys.append(sep)
        left.keys.extend(right.keys)
        if not left.leaf:
            left.children.extend(right.children)
        self.splits_or_merges += 1
        events.append(f"Merged around separator {sep}")

    def _fill(self, node: _BTNode, idx: int, events: list[str]) -> None:
        if idx > 0 and len(node.children[idx - 1].keys) >= self._t:
            child, sib = node.children[idx], node.children[idx - 1]
            child.keys.insert(0, node.keys[idx - 1])
            if not child.leaf:
                child.children.insert(0, sib.children.pop())
            node.keys[idx - 1] = sib.keys.pop()
            events.append("Borrowed from left sibling")
        elif idx + 1 < len(node.children) and len(node.children[idx + 1].keys) >= self._t:
            child, sib = node.children[idx], node.children[idx + 1]
            child.keys.append(node.keys[idx])
            if not child.leaf:
                child.children.append(sib.children.pop(0))
            node.keys[idx] = sib.keys.pop(0)
            events.append("Borrowed from right sibling")
        elif idx + 1 < len(node.children):
            self._merge(node, idx, events)
        else:
            self._merge(node, idx - 1, events)

    def _remove_node(self, node: _BTNode, key: int, events: list[str]) -> None:
        idx = 0
        while idx < len(node.keys) and node.keys[idx] < key:
            idx += 1
        if idx < len(node.keys) and node.keys[idx] == key:
            if node.leaf:
                node.keys.pop(idx)
                return
            if len(node.children[idx].keys) >= self._t:
                curr = node.children[idx]
                while not curr.leaf:
                    curr = curr.children[-1]
                pred = curr.keys[-1]
                node.keys[idx] = pred
                self._remove_node(node.children[idx], pred, events)
            elif len(node.children[idx + 1].keys) >= self._t:
                curr = node.children[idx + 1]
                while not curr.leaf:
                    curr = curr.children[0]
                succ = curr.keys[0]
                node.keys[idx] = succ
                self._remove_node(node.children[idx + 1], succ, events)
            else:
                self._merge(node, idx, events)
                self._remove_node(node.children[idx], key, events)
            return
        if node.leaf:
            return
        was_last = idx == len(node.keys)
        if len(node.children[idx].keys) < self._t:
            self._fill(node, idx, events)
        if was_last and idx > len(node.keys):
            self._remove_node(node.children[idx - 1], key, events)
        else:
            self._remove_node(node.children[idx], key, events)

    def delete(self, key: int) -> bool:
        op = f"Delete {key}"
        if self._root is None or not self._contains(key):
            self._record(op, f"Key {key} not found in B-Tree.", "missing")
            return False
        events: list[str] = []
        self._remove_node(self._root, key, events)
        if not self._root.keys:
            self._root = None if self._root.leaf else self._root.children[0]
        self._size -= 1
        if events:
            self._record(op, f"Deleted {key} -> {'; '.join(events)} (height={self._height()}).", "merge")
        else:
            self._record(op, f"Deleted {key} directly from page.", "delete")
        return True

    def search(self, key: int) -> bool:
        op = f"Search {key}"
        hops = 0
        curr = self._root
        while curr is not None:
            hops += 1
            i = 0
            while i < len(curr.keys) and curr.keys[i] < key:
                i += 1
            if i < len(curr.keys) and curr.keys[i] == key:
                self._record(op, f"Found {key} in {hops} page visit(s).", "found", ok_key=key)
                return True
            if curr.leaf:
                break
            curr = curr.children[i]
        self._record(op, f"Key {key} not found after {hops} page visit(s).", "missing")
        return False


def run_sequence(ops: Sequence[tuple[str, int]]) -> dict[str, list[StepSnapshot]]:
    avl = RecordedAVL()
    rb = RecordedRB()
    bt = RecordedBTree(min_degree=2)
    for op, key in ops:
        avl.apply(op, key)
        rb.apply(op, key)
        bt.apply(op, key)
    return {"AVL": avl.steps, "RB": rb.steps, "BTree": bt.steps}
