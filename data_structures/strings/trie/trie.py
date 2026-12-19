"""Prefix Tree (Trie) with O(L) insert/contains/remove/prefix counts & sorted autocomplete."""

from __future__ import annotations

from dataclasses import dataclass, field
from typing import Optional


@dataclass
class _Node:
    children: dict[str, _Node] = field(default_factory=dict)
    subtree_words: int = 0
    is_word: bool = False


class Trie:
    """Prefix tree supporting O(L) operations, safe pruning remove, and sorted autocomplete."""

    def __init__(self) -> None:
        self._root = _Node()
        self._size = 0

    def __len__(self) -> int:
        return self._size

    def __contains__(self, word: object) -> bool:
        return isinstance(word, str) and self.contains(word)

    @property
    def size(self) -> int:
        return self._size

    @property
    def empty(self) -> bool:
        return self._size == 0

    def clear(self) -> None:
        self._root = _Node()
        self._size = 0

    def _walk(self, prefix: str) -> Optional[_Node]:
        curr = self._root
        for ch in prefix:
            nxt = curr.children.get(ch)
            if nxt is None:
                return None
            curr = nxt
        return curr

    def insert(self, word: str) -> bool:
        if self.contains(word):
            return False
        curr = self._root
        curr.subtree_words += 1
        for ch in word:
            nxt = curr.children.get(ch)
            if nxt is None:
                nxt = _Node()
                curr.children[ch] = nxt
            curr = nxt
            curr.subtree_words += 1
        curr.is_word = True
        self._size += 1
        return True

    def contains(self, word: str) -> bool:
        node = self._walk(word)
        return node is not None and node.is_word

    def starts_with(self, prefix: str) -> bool:
        node = self._walk(prefix)
        return node is not None and node.subtree_words > 0

    def count_words_with_prefix(self, prefix: str) -> int:
        node = self._walk(prefix)
        return 0 if node is None else node.subtree_words

    def remove(self, word: str) -> bool:
        if not self.contains(word):
            return False
        path: list[tuple[_Node, str]] = []
        curr = self._root
        curr.subtree_words -= 1
        for ch in word:
            path.append((curr, ch))
            curr = curr.children[ch]
            curr.subtree_words -= 1
        curr.is_word = False
        self._size -= 1

        for parent, ch in reversed(path):
            if parent.children[ch].subtree_words == 0:
                del parent.children[ch]
            else:
                break
        return True

    def autocomplete(self, prefix: str) -> list[str]:
        node = self._walk(prefix)
        if node is None or node.subtree_words == 0:
            return []
        results: list[str] = []
        chars = list(prefix)
        if node.is_word:
            results.append("".join(chars))
        stack: list[tuple[_Node, list[str], int]] = [(node, sorted(node.children), 0)]

        while stack:
            curr, keys, idx = stack[-1]
            if idx < len(keys):
                ch = keys[idx]
                stack[-1] = (curr, keys, idx + 1)
                child = curr.children[ch]
                chars.append(ch)
                if child.is_word:
                    results.append("".join(chars))
                stack.append((child, sorted(child.children), 0))
            else:
                stack.pop()
                if stack:
                    chars.pop()
        return results
