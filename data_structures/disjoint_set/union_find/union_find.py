"""Disjoint Set Union (Union-Find) with union by size and iterative path compression."""

from __future__ import annotations


class UnionFind:
    """Maintains dynamic connected components in O(alpha(n)) amortized time per operation."""

    def __init__(self, n: int = 0) -> None:
        if n < 0:
            raise ValueError("UnionFind size must be non-negative")
        self._parent = list(range(n))
        self._comp_size = [1] * n
        self._num_components = n

    def __len__(self) -> int:
        return len(self._parent)

    @property
    def size(self) -> int:
        return len(self._parent)

    @property
    def empty(self) -> bool:
        return len(self._parent) == 0

    @property
    def num_components(self) -> int:
        return self._num_components

    def _check_index(self, x: int) -> None:
        if not (0 <= x < len(self._parent)):
            raise IndexError("UnionFind element index out of range")

    def find(self, x: int) -> int:
        self._check_index(x)
        root = x
        while self._parent[root] != root:
            root = self._parent[root]
        while self._parent[x] != root:
            nxt = self._parent[x]
            self._parent[x] = root
            x = nxt
        return root

    def unite(self, p: int, q: int) -> bool:
        r1 = self.find(p)
        r2 = self.find(q)
        if r1 == r2:
            return False
        if self._comp_size[r1] < self._comp_size[r2]:
            r1, r2 = r2, r1
        self._parent[r2] = r1
        self._comp_size[r1] += self._comp_size[r2]
        self._num_components -= 1
        return True

    def connected(self, p: int, q: int) -> bool:
        return self.find(p) == self.find(q)

    def component_size(self, p: int) -> int:
        return self._comp_size[self.find(p)]

    def add_element(self) -> int:
        idx = len(self._parent)
        self._parent.append(idx)
        self._comp_size.append(1)
        self._num_components += 1
        return idx

    def reset(self) -> None:
        n = len(self._parent)
        self._parent = list(range(n))
        self._comp_size = [1] * n
        self._num_components = n

    def components(self) -> list[list[int]]:
        buckets: dict[int, list[int]] = {}
        for i in range(len(self._parent)):
            r = self.find(i)
            buckets.setdefault(r, []).append(i)
        return list(buckets.values())
