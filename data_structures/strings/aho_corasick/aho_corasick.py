"""Aho-Corasick Multi-Pattern String Matching Automaton with Failure & Dictionary Links."""

from __future__ import annotations

from collections import deque
from dataclasses import dataclass, field
from typing import Iterable


@dataclass(frozen=True)
class AhoMatch:
    pattern_id: int
    start: int
    end: int


@dataclass
class _Node:
    next: dict[str, int] = field(default_factory=dict)
    fail: int = 0
    dict_link: int = 0
    outputs: list[int] = field(default_factory=list)


class AhoCorasick:
    """Flat-arena Aho-Corasick automaton reporting all overlapping pattern matches."""

    def __init__(self, patterns: Iterable[str] = ()) -> None:
        self._nodes: list[_Node] = [_Node()]
        self._patterns: list[str] = []
        self._built = True
        for p in patterns:
            self.add_pattern(p)
        if self._patterns:
            self.build()

    @property
    def pattern_count(self) -> int:
        return len(self._patterns)

    def pattern(self, pattern_id: int) -> str:
        if not (0 <= pattern_id < len(self._patterns)):
            raise IndexError("pattern_id out of range")
        return self._patterns[pattern_id]

    def add_pattern(self, pattern: str) -> int:
        if not pattern:
            raise ValueError("pattern must be non-empty")
        pat_id = len(self._patterns)
        self._patterns.append(pattern)

        state = 0
        for ch in pattern:
            nxt = self._nodes[state].next.get(ch)
            if nxt is None:
                nxt = len(self._nodes)
                self._nodes[state].next[ch] = nxt
                self._nodes.append(_Node())
            state = nxt
        self._nodes[state].outputs.append(pat_id)
        self._built = False
        return pat_id

    def build(self) -> None:
        for node in self._nodes:
            node.fail = 0
            node.dict_link = 0
        q: deque[int] = deque()
        for child in self._nodes[0].next.values():
            self._nodes[child].fail = 0
            self._nodes[child].dict_link = 0
            q.append(child)

        while q:
            u = q.popleft()
            for ch, v in self._nodes[u].next.items():
                f = self._nodes[u].fail
                while f != 0 and ch not in self._nodes[f].next:
                    f = self._nodes[f].fail
                target = self._nodes[f].next.get(ch, 0)
                self._nodes[v].fail = target
                self._nodes[v].dict_link = target if self._nodes[target].outputs else self._nodes[target].dict_link
                q.append(v)
        self._built = True

    def search(self, text: str) -> list[AhoMatch]:
        if not self._built:
            self.build()
        if not self._patterns or not text:
            return []
        matches: list[AhoMatch] = []
        state = 0
        for i, ch in enumerate(text):
            while state != 0 and ch not in self._nodes[state].next:
                state = self._nodes[state].fail
            state = self._nodes[state].next.get(ch, 0)
            out = state
            while out != 0:
                for pat_id in self._nodes[out].outputs:
                    plen = len(self._patterns[pat_id])
                    matches.append(AhoMatch(pattern_id=pat_id, start=i + 1 - plen, end=i + 1))
                out = self._nodes[out].dict_link
        return matches

    def contains_any(self, text: str) -> bool:
        if not self._built:
            self.build()
        if not self._patterns or not text:
            return False
        state = 0
        for ch in text:
            while state != 0 and ch not in self._nodes[state].next:
                state = self._nodes[state].fail
            state = self._nodes[state].next.get(ch, 0)
            if self._nodes[state].outputs or self._nodes[state].dict_link != 0:
                return True
        return False
