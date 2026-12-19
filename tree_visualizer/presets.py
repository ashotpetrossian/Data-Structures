"""Curated operation presets showcasing AVL rotations, Red-Black fixups, and B-Tree splits."""

from __future__ import annotations

import random
from typing import Optional

Op = tuple[str, int]


def get_presets() -> dict[str, list[Op]]:
    return {
        "Ascending Stress (1..15)": [("insert", k) for k in range(1, 16)],
        "LR / RL Double Rotations": [
            ("insert", 30), ("insert", 10), ("insert", 20),
            ("insert", 50), ("insert", 40), ("insert", 25),
            ("insert", 22), ("insert", 35), ("insert", 32),
            ("search", 22),
        ],
        "Red-Black Recolor Cascade": [
            ("insert", 10), ("insert", 5), ("insert", 20),
            ("insert", 25), ("insert", 22), ("insert", 30),
            ("insert", 2), ("insert", 7), ("insert", 15),
            ("insert", 18), ("insert", 1), ("insert", 12),
        ],
        "Build + Internal Deletes": [
            ("insert", 20), ("insert", 10), ("insert", 30),
            ("insert", 5), ("insert", 15), ("insert", 25),
            ("insert", 40), ("insert", 35), ("insert", 50),
            ("insert", 12), ("insert", 18), ("insert", 22),
            ("delete", 20), ("delete", 10), ("delete", 25), ("delete", 5),
        ],
    }


def make_random_preset(count: int = 14, seed: Optional[int] = None) -> list[Op]:
    if isinstance(count, bool) or not isinstance(count, int):
        raise TypeError("count must be an integer between 1 and 98")
    if not (1 <= count <= 98):
        raise ValueError("count must be between 1 and 98")
    rng = random.Random(seed) if seed is not None else random
    keys = rng.sample(range(1, 99), count)
    if count <= 3:
        return [("insert", k) for k in keys]
    ops: list[Op] = [("insert", k) for k in keys[: count - 3]]
    for k in keys[:2]:
        ops.append(("delete", k))
    ops.append(("insert", keys[-1]))
    return ops
