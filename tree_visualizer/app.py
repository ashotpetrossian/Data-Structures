"""Interactive Dark-Slate Desktop Visualizer comparing AVL, Red-Black, and B-Tree live."""

from __future__ import annotations

from collections import deque
import sys
import tkinter as tk
from tkinter import font as tkfont
from tkinter import ttk
from typing import Optional

from presets import Op, get_presets, make_random_preset
from tree_models import RecordedAVL, RecordedBTree, RecordedRB, StepSnapshot, VisualNode

BG_ROOT = "#0b1120"
BG_PANEL = "#0f172a"
BG_CARD = "#172033"
BORDER = "#1e293b"
TEXT_MAIN = "#f8fafc"
TEXT_SUB = "#94a3b8"
ACCENT = "#38bdf8"
GREEN = "#22c55e"
AMBER = "#f59e0b"
RED = "#ef4444"
PURPLE = "#a855f7"

TREE_LABELS = {
    "AVL": "AVL Tree (|BF| <= 1)",
    "RB": "Red-Black Tree (bh uniform)",
    "BTree": "B-Tree (t = 2, 1..3 keys)",
}


def enable_windows_hidpi() -> None:
    if sys.platform == "win32":
        try:
            import ctypes

            ctypes.windll.shcore.SetProcessDpiAwareness(1)
        except Exception:
            pass


class TreeVisualizerApp:
    """Zero-dependency Tkinter desktop visualizer with synced 3-tree comparison."""

    def __init__(self, root: tk.Tk) -> None:
        self.root = root
        self.root.title("Balanced Tree Visualizer — AVL vs Red-Black vs B-Tree")
        self.root.configure(bg=BG_ROOT)
        self.root.geometry("1280x780")
        self.root.minsize(1020, 660)

        self._presets = get_presets()
        self._active_tree = tk.StringVar(value="AVL")
        self._preset_var = tk.StringVar(value="Ascending Stress (1..15)")
        self._key_var = tk.StringVar(value="")
        self._speed_ms = tk.IntVar(value=650)

        self._avl = RecordedAVL()
        self._rb = RecordedRB()
        self._bt = RecordedBTree(min_degree=2)
        self._step_idx = 0
        self._playing = False
        self._after_id: Optional[str] = None
        self._resize_after_id: Optional[str] = None

        self._build_styles()
        self._build_layout()
        self._bind_shortcuts()
        self.root.protocol("WM_DELETE_WINDOW", self.close)
        self.load_preset("Ascending Stress (1..15)")

    def _build_styles(self) -> None:
        style = ttk.Style(self.root)
        try:
            style.theme_use("clam")
        except tk.TclError:
            pass
        style.configure("TCombobox", fieldbackground=BG_CARD, background=BG_CARD, foreground=TEXT_MAIN)
        style.map(
            "TCombobox",
            fieldbackground=[("readonly", BG_CARD)],
            foreground=[("readonly", TEXT_MAIN)],
            selectbackground=[("readonly", BG_CARD)],
            selectforeground=[("readonly", TEXT_MAIN)],
        )
        style.configure(
            "Horizontal.TScrollbar",
            background=BORDER,
            troughcolor=BG_ROOT,
            arrowcolor=TEXT_SUB,
            bordercolor=BG_ROOT,
        )

    def _build_layout(self) -> None:
        # Top Header Bar (fixed height)
        header = tk.Frame(self.root, bg=BG_PANEL, height=58, highlightbackground=BORDER, highlightthickness=1)
        header.pack(side=tk.TOP, fill=tk.X, padx=12, pady=(10, 6))
        header.pack_propagate(False)

        tk.Label(
            header,
            text="Balanced Tree Visualizer",
            font=("Segoe UI", 15, "bold"),
            fg=TEXT_MAIN,
            bg=BG_PANEL,
        ).pack(side=tk.LEFT, padx=(14, 10))

        tk.Label(
            header,
            text="Compare AVL rotations, Red-Black color fixups, and B-Tree page splits on the same operations",
            font=("Segoe UI", 10),
            fg=TEXT_SUB,
            bg=BG_PANEL,
        ).pack(side=tk.LEFT)

        # Main Content Area
        body = tk.Frame(self.root, bg=BG_ROOT)
        body.pack(side=tk.TOP, fill=tk.BOTH, expand=True, padx=12, pady=(0, 10))

        # Left Pane: Scrollable Canvas + Fixed Annotation Banner
        left = tk.Frame(body, bg=BG_ROOT)
        left.pack(side=tk.LEFT, fill=tk.BOTH, expand=True, padx=(0, 10))

        canvas_wrap = tk.Frame(left, bg=BG_ROOT)
        canvas_wrap.pack(side=tk.TOP, fill=tk.BOTH, expand=True)

        self.canvas = tk.Canvas(
            canvas_wrap,
            bg=BG_PANEL,
            highlightbackground=BORDER,
            highlightthickness=1,
            bd=0,
        )
        self.hscroll = ttk.Scrollbar(canvas_wrap, orient=tk.HORIZONTAL, command=self.canvas.xview)
        self.canvas.configure(xscrollcommand=self.hscroll.set)
        self.canvas.pack(side=tk.TOP, fill=tk.BOTH, expand=True)
        self.hscroll.pack(side=tk.BOTTOM, fill=tk.X)
        self.canvas.bind("<Configure>", self._on_canvas_resize)

        # Fixed-height narration card below canvas (never shifts window size!)
        banner = tk.Frame(left, bg=BG_PANEL, height=82, highlightbackground=BORDER, highlightthickness=1)
        banner.pack(side=tk.BOTTOM, fill=tk.X, pady=(8, 0))
        banner.pack_propagate(False)

        top_row = tk.Frame(banner, bg=BG_PANEL)
        top_row.pack(fill=tk.X, padx=12, pady=(8, 2))
        self.step_pill = tk.Label(
            top_row,
            text="Step 0 / 0",
            font=("Consolas", 10, "bold"),
            fg=ACCENT,
            bg="#0c4a6e",
            padx=8,
            pady=1,
        )
        self.step_pill.pack(side=tk.LEFT)

        # Pack invariant badge BEFORE op_lbl so it is never clipped at minsize!
        self.invariant_lbl = tk.Label(
            top_row,
            text="Invariants: OK",
            font=("Consolas", 10, "bold"),
            fg=GREEN,
            bg=BG_PANEL,
        )
        self.invariant_lbl.pack(side=tk.RIGHT)

        self.op_lbl = tk.Label(
            top_row,
            text="Init",
            font=("Consolas", 10, "bold"),
            fg=TEXT_MAIN,
            bg=BG_PANEL,
            anchor="w",
        )
        self.op_lbl.pack(side=tk.LEFT, fill=tk.X, expand=True, padx=(10, 8))

        self.note_lbl = tk.Label(
            banner,
            text="",
            font=("Segoe UI", 10),
            fg="#e2e8f0",
            bg=BG_PANEL,
            anchor="w",
            justify=tk.LEFT,
            wraplength=580,
        )
        self.note_lbl.pack(fill=tk.X, padx=12, pady=(2, 4))
        banner.bind("<Configure>", lambda e: self.note_lbl.config(wraplength=max(e.width - 24, 200)))

        # Right Control Panel (strictly fixed width = 360px -> zero jitter!)
        right = tk.Frame(body, bg=BG_PANEL, width=360, highlightbackground=BORDER, highlightthickness=1)
        right.pack(side=tk.RIGHT, fill=tk.Y)
        right.pack_propagate(False)

        # Section 1: Tree Switcher
        self._section_label(right, "ACTIVE TREE")
        tree_box = tk.Frame(right, bg=BG_PANEL)
        tree_box.pack(fill=tk.X, padx=12, pady=(0, 8))
        for key in ("AVL", "RB", "BTree"):
            tk.Radiobutton(
                tree_box,
                text=TREE_LABELS[key],
                variable=self._active_tree,
                value=key,
                command=self._on_tree_switch,
                font=("Segoe UI", 10, "bold"),
                fg=TEXT_MAIN,
                bg=BG_CARD,
                selectcolor="#0c4a6e",
                activebackground=BG_CARD,
                activeforeground=ACCENT,
                indicatoron=True,
                anchor="w",
                padx=8,
                pady=4,
            ).pack(fill=tk.X, pady=2)

        # Section 2: Presets
        self._section_label(right, "PRESET WORKLOAD")
        preset_row = tk.Frame(right, bg=BG_PANEL)
        preset_row.pack(fill=tk.X, padx=12, pady=(0, 6))
        self.preset_combo = ttk.Combobox(
            preset_row,
            textvariable=self._preset_var,
            values=list(self._presets.keys()),
            state="readonly",
            font=("Segoe UI", 9),
        )
        self.preset_combo.pack(side=tk.LEFT, fill=tk.X, expand=True, padx=(0, 6))
        self.preset_combo.bind("<<ComboboxSelected>>", lambda _e: self.load_preset(self._preset_var.get()))

        self._btn(preset_row, "Random", self.load_random, bg="#3b0764", fg="#e9d5ff", width=8).pack(side=tk.RIGHT)

        # Section 3: Live Custom Operation
        self._section_label(right, "INTERACTIVE OPERATION (SYNCED ALL 3)")
        op_frame = tk.Frame(right, bg=BG_PANEL)
        op_frame.pack(fill=tk.X, padx=12, pady=(0, 8))

        self.key_entry = tk.Entry(
            op_frame,
            textvariable=self._key_var,
            font=("Consolas", 11, "bold"),
            bg=BG_CARD,
            fg=TEXT_MAIN,
            insertbackground=ACCENT,
            relief=tk.FLAT,
            width=8,
        )
        self.key_entry.pack(side=tk.LEFT, ipady=4, padx=(0, 6))
        self.key_entry.bind("<Return>", lambda _e: self.apply_custom("insert"))

        self._btn(op_frame, "Insert", lambda: self.apply_custom("insert"), bg="#14532d", fg="#86efac", width=7).pack(side=tk.LEFT, padx=2)
        self._btn(op_frame, "Delete", lambda: self.apply_custom("delete"), bg="#450a0a", fg="#fca5a5", width=7).pack(side=tk.LEFT, padx=2)
        self._btn(op_frame, "Search", lambda: self.apply_custom("search"), bg="#0c4a6e", fg="#bae6fd", width=7).pack(side=tk.LEFT, padx=2)

        # Section 4: Playback Controls
        self._section_label(right, "STEP PLAYBACK")
        pb_row = tk.Frame(right, bg=BG_PANEL)
        pb_row.pack(fill=tk.X, padx=12, pady=(0, 6))
        self._btn(pb_row, "|<", self.jump_start, width=4).pack(side=tk.LEFT, padx=2)
        self._btn(pb_row, "< Prev", self.step_back, width=7).pack(side=tk.LEFT, padx=2)
        self.play_btn = self._btn(pb_row, "Play", self.toggle_play, bg="#0c4a6e", fg="#bae6fd", width=8)
        self.play_btn.pack(side=tk.LEFT, padx=2)
        self._btn(pb_row, "Next >", self.step_forward, width=7).pack(side=tk.LEFT, padx=2)
        self._btn(pb_row, ">|", self.jump_end, width=4).pack(side=tk.LEFT, padx=2)

        spd_row = tk.Frame(right, bg=BG_PANEL)
        spd_row.pack(fill=tk.X, padx=12, pady=(2, 8))
        tk.Label(spd_row, text="Delay (ms):", font=("Segoe UI", 9), fg=TEXT_SUB, bg=BG_PANEL).pack(side=tk.LEFT)
        tk.Scale(
            spd_row,
            from_=150,
            to=1400,
            resolution=50,
            orient=tk.HORIZONTAL,
            variable=self._speed_ms,
            bg=BG_PANEL,
            fg=TEXT_MAIN,
            troughcolor=BG_CARD,
            highlightthickness=0,
            showvalue=True,
            font=("Consolas", 9),
        ).pack(side=tk.LEFT, fill=tk.X, expand=True, padx=(6, 6))
        self._btn(spd_row, "Clear", self.clear_all, bg="#1e293b", fg=TEXT_SUB, width=6).pack(side=tk.RIGHT)

        # Section 5: Side-by-Side 3-Tree Comparison Metrics
        self._section_label(right, "LIVE COMPARISON AT CURRENT STEP")
        table = tk.Frame(right, bg=BG_CARD, highlightbackground=BORDER, highlightthickness=1)
        table.pack(fill=tk.X, padx=12, pady=(0, 8))

        headers = ("Tree", "Height", "Rot", "Recol", "Spl/Mrg")
        for col, h in enumerate(headers):
            tk.Label(
                table,
                text=h,
                font=("Consolas", 9, "bold"),
                fg=TEXT_SUB,
                bg=BG_CARD,
                width=7 if col == 0 else 6,
                anchor="w" if col == 0 else "e",
            ).grid(row=0, column=col, padx=5, pady=(6, 3))

        self._cmp_cells: dict[str, list[tk.Label]] = {}
        for r_idx, tkey in enumerate(("AVL", "RB", "BTree"), start=1):
            row_labels: list[tk.Label] = []
            for col in range(5):
                lbl = tk.Label(
                    table,
                    text=tkey if col == 0 else "0",
                    font=("Consolas", 10, "bold" if col == 0 else "normal"),
                    fg=ACCENT if col == 0 else TEXT_MAIN,
                    bg=BG_CARD,
                    width=7 if col == 0 else 6,
                    anchor="w" if col == 0 else "e",
                )
                lbl.grid(row=r_idx, column=col, padx=5, pady=4)
                row_labels.append(lbl)
            self._cmp_cells[tkey] = row_labels

        # Shortcut Footer
        tk.Label(
            right,
            text="Shortcuts: Space = Play/Pause | Left/Right = Step | R = Reset",
            font=("Segoe UI", 8),
            fg=TEXT_SUB,
            bg=BG_PANEL,
        ).pack(side=tk.BOTTOM, pady=8)

    def _section_label(self, parent: tk.Widget, text: str) -> None:
        tk.Label(
            parent,
            text=text,
            font=("Segoe UI", 9, "bold"),
            fg=TEXT_SUB,
            bg=BG_PANEL,
            anchor="w",
        ).pack(fill=tk.X, padx=12, pady=(8, 3))

    def _btn(
        self,
        parent: tk.Widget,
        text: str,
        cmd: object,
        bg: str = BG_CARD,
        fg: str = TEXT_MAIN,
        width: int = 8,
    ) -> tk.Button:
        return tk.Button(
            parent,
            text=text,
            command=cmd,  # type: ignore[arg-type]
            bg=bg,
            fg=fg,
            activebackground="#334155",
            activeforeground=TEXT_MAIN,
            relief=tk.FLAT,
            font=("Segoe UI", 9, "bold"),
            width=width,
            cursor="hand2",
            pady=4,
        )

    def _bind_shortcuts(self) -> None:
        self.root.bind("<space>", self._key_play)
        self.root.bind("<Right>", self._key_next)
        self.root.bind("<Left>", self._key_prev)
        self.root.bind("<r>", self._key_reset)
        self.root.bind("<R>", self._key_reset)

    def _shortcut_blocked(self) -> bool:
        try:
            widget = self.root.focus_get()
        except (KeyError, tk.TclError):
            return True
        if widget is None:
            return False
        return widget.winfo_class() in {
            "Entry",
            "TEntry",
            "TCombobox",
            "Scale",
            "TScale",
            "Button",
            "TButton",
            "Radiobutton",
            "TRadiobutton",
        }

    def _key_play(self, _e: tk.Event) -> None:  # type: ignore[type-arg]
        if not self._shortcut_blocked():
            self.toggle_play()

    def _key_next(self, _e: tk.Event) -> None:  # type: ignore[type-arg]
        if not self._shortcut_blocked():
            self.step_forward()

    def _key_prev(self, _e: tk.Event) -> None:  # type: ignore[type-arg]
        if not self._shortcut_blocked():
            self.step_back()

    def _key_reset(self, _e: tk.Event) -> None:  # type: ignore[type-arg]
        if not self._shortcut_blocked():
            self.jump_start()

    # ------------------------------------------------------------------
    # Data & Playback Control
    # ------------------------------------------------------------------

    def _all_steps(self) -> dict[str, list[StepSnapshot]]:
        return {"AVL": self._avl.steps, "RB": self._rb.steps, "BTree": self._bt.steps}

    def _current_steps(self) -> list[StepSnapshot]:
        return self._all_steps()[self._active_tree.get()]

    def load_ops(self, ops: list[Op]) -> None:
        self.pause()
        self._avl = RecordedAVL()
        self._rb = RecordedRB()
        self._bt = RecordedBTree(min_degree=2)
        for op, key in ops:
            self._avl.apply(op, key)
            self._rb.apply(op, key)
            self._bt.apply(op, key)
        self._step_idx = len(self._avl.steps) - 1
        self.render()

    def load_preset(self, name: str) -> None:
        self.load_ops(self._presets[name])

    def load_random(self) -> None:
        self.load_ops(make_random_preset(14))

    def clear_all(self) -> None:
        self.load_ops([])

    def apply_custom(self, op: str) -> None:
        raw = self._key_var.get().strip()
        try:
            key = int(raw)
        except ValueError:
            self.note_lbl.config(text="Enter an integer key (e.g., 42) in the box first.", fg=AMBER)
            return
        if not (-99999 <= key <= 99999):
            self.note_lbl.config(text="Please enter an integer key between -99999 and 99999.", fg=AMBER)
            return
        self.pause()
        self._avl.apply(op, key)
        self._rb.apply(op, key)
        self._bt.apply(op, key)
        self._step_idx = len(self._avl.steps) - 1
        self._key_var.set("")
        self.render()

    def _on_tree_switch(self) -> None:
        self.render()

    def jump_start(self) -> None:
        self.pause()
        self._step_idx = 0
        self.render()

    def jump_end(self) -> None:
        self.pause()
        self._step_idx = len(self._current_steps()) - 1
        self.render()

    def step_back(self) -> None:
        self.pause()
        if self._step_idx > 0:
            self._step_idx -= 1
            self.render()

    def step_forward(self) -> None:
        self.pause()
        if self._step_idx + 1 < len(self._current_steps()):
            self._step_idx += 1
            self.render()

    def toggle_play(self) -> None:
        if self._playing:
            self.pause()
            return
        if self._step_idx + 1 >= len(self._current_steps()):
            self._step_idx = 0
            self.render()
        self._playing = True
        self.play_btn.config(text="Pause", bg="#451a03", fg="#fde68a")
        self._schedule_tick()

    def pause(self) -> None:
        self._playing = False
        if self._after_id is not None:
            self.root.after_cancel(self._after_id)
            self._after_id = None
        if hasattr(self, "play_btn"):
            self.play_btn.config(text="Play", bg="#0c4a6e", fg="#bae6fd")

    def close(self) -> None:
        self.pause()
        if self._resize_after_id is not None:
            self.root.after_cancel(self._resize_after_id)
            self._resize_after_id = None
        try:
            if self.root.winfo_exists():
                self.root.destroy()
        except tk.TclError:
            pass

    def _schedule_tick(self) -> None:
        if not self._playing:
            return
        self._after_id = self.root.after(self._speed_ms.get(), self._tick)

    def _tick(self) -> None:
        self._after_id = None
        if not self._playing:
            return
        if self._step_idx + 1 < len(self._current_steps()):
            self._step_idx += 1
            self.render()
            self._schedule_tick()
        else:
            self.pause()

    def _on_canvas_resize(self, _e: tk.Event) -> None:  # type: ignore[type-arg]
        if self._resize_after_id is not None:
            self.root.after_cancel(self._resize_after_id)
        self._resize_after_id = self.root.after(20, self._on_resize_fire)

    def _on_resize_fire(self) -> None:
        self._resize_after_id = None
        self.render()

    # ------------------------------------------------------------------
    # Rendering
    # ------------------------------------------------------------------

    def render(self) -> None:
        all_steps = self._all_steps()
        active_key = self._active_tree.get()
        steps = all_steps[active_key]
        idx = max(0, min(self._step_idx, len(steps) - 1))
        snap = steps[idx]

        # Update top banner
        self.step_pill.config(text=f"Step {idx} / {len(steps) - 1}")
        self.op_lbl.config(text=f"{TREE_LABELS[active_key]}  |  {snap.op_label}  ({snap.extra_metric})")
        self.invariant_lbl.config(
            text="Invariants: OK" if snap.invariant_ok else "Invariants: FAIL",
            fg=GREEN if snap.invariant_ok else RED,
        )
        self.note_lbl.config(text=snap.note, fg="#e2e8f0")

        # Update 3-tree comparison table at exact same step index
        for tkey in ("AVL", "RB", "BTree"):
            s = all_steps[tkey][min(idx, len(all_steps[tkey]) - 1)]
            is_sel = tkey == active_key
            row = self._cmp_cells[tkey]
            row[0].config(fg=ACCENT if is_sel else TEXT_SUB)
            row[1].config(text=str(s.height), fg=TEXT_MAIN if is_sel else TEXT_SUB)
            row[2].config(text=str(s.rotations), fg=AMBER if s.rotations > 0 else TEXT_SUB)
            row[3].config(text=str(s.recolors), fg=PURPLE if s.recolors > 0 else TEXT_SUB)
            row[4].config(text=str(s.splits_or_merges), fg=GREEN if s.splits_or_merges > 0 else TEXT_SUB)

        self.canvas.delete("all")
        w = max(self.canvas.winfo_width(), 200)
        h = max(self.canvas.winfo_height(), 200)

        if snap.root is None:
            self.canvas.configure(scrollregion=(0, 0, w, h))
            self.canvas.create_text(
                w // 2,
                h // 2,
                text="Tree is empty — pick a preset or insert keys on the right.",
                fill=TEXT_SUB,
                font=("Segoe UI", 12),
            )
            return

        if active_key == "BTree":
            self._draw_btree(snap.root, w, h)
        else:
            self._draw_binary_tree(snap.root, w, h, active_key)

    def _draw_binary_tree(self, root: VisualNode, view_w: int, view_h: int, kind: str) -> None:
        # Compute inorder x-ranks so nodes NEVER overlap regardless of tree shape!
        coords: dict[int, tuple[float, float]] = {}
        max_depth = 0
        counter = 0

        def _layout(n: Optional[VisualNode], depth: int) -> None:
            nonlocal counter, max_depth
            if n is None:
                return
            max_depth = max(max_depth, depth)
            _layout(n.left, depth + 1)
            coords[id(n)] = (float(counter), float(depth))
            counter += 1
            _layout(n.right, depth + 1)

        _layout(root, 0)
        pad_x = 52
        pad_y = 58
        radius = 22 if counter <= 16 else (18 if counter <= 28 else 14)
        min_step = max(2 * radius + 16, 40)
        draw_w = max(view_w, 2 * pad_x + max(counter - 1, 1) * min_step)
        usable_w = max(draw_w - 2 * pad_x, 120)
        usable_h = max(view_h - 2 * pad_y, 120)
        denom_x = max(counter - 1, 1)
        denom_y = max(max_depth, 1)
        self.canvas.configure(scrollregion=(0, 0, draw_w, view_h))

        def _xy(n: VisualNode) -> tuple[float, float]:
            rx, ry = coords[id(n)]
            x = (draw_w / 2.0) if counter == 1 else (pad_x + (rx / denom_x) * usable_w)
            y = pad_y + (ry / denom_y) * usable_h
            return x, y

        def _draw_edges(n: Optional[VisualNode]) -> None:
            if n is None:
                return
            x1, y1 = _xy(n)
            for child in (n.left, n.right):
                if child is not None:
                    x2, y2 = _xy(child)
                    self.canvas.create_line(x1, y1, x2, y2, fill="#475569", width=2)
                    _draw_edges(child)

        def _draw_nodes(n: Optional[VisualNode]) -> None:
            if n is None:
                return
            x, y = _xy(n)
            if kind == "RB":
                fill = "#991b1b" if n.style == "red" else "#1e293b"
                outline = "#f87171" if n.style == "red" else "#cbd5e1"
                if "*" in n.badge:
                    outline = GREEN
                elif "+" in n.badge:
                    outline = ACCENT
            else:
                fill_map = {"default": "#1e293b", "active": "#0c4a6e", "warn": "#450a0a", "ok": "#14532d"}
                out_map = {"default": "#64748b", "active": ACCENT, "warn": RED, "ok": GREEN}
                fill = fill_map.get(n.style, "#1e293b")
                outline = out_map.get(n.style, "#64748b")

            self.canvas.create_oval(x - radius, y - radius, x + radius, y + radius, fill=fill, outline=outline, width=2)
            self.canvas.create_text(x, y, text=n.label, fill=TEXT_MAIN, font=("Consolas", 11 if radius >= 18 else 9, "bold"))
            if n.badge:
                self.canvas.create_text(x, y - radius - 10, text=n.badge, fill=TEXT_SUB, font=("Consolas", 8, "bold"))
            _draw_nodes(n.left)
            _draw_nodes(n.right)

        _draw_edges(root)
        _draw_nodes(root)

    def _draw_btree(self, root: VisualNode, view_w: int, view_h: int) -> None:
        levels: list[list[VisualNode]] = []
        queue: deque[tuple[VisualNode, int]] = deque([(root, 0)])
        while queue:
            node, d = queue.popleft()
            if d == len(levels):
                levels.append([])
            levels[d].append(node)
            for ch in node.children:
                queue.append((ch, d + 1))

        # Measure real font pixel widths so page labels NEVER overflow their boxes!
        gap = 14
        side_pad = 24
        chosen_font_size = 8
        measured_widths: dict[int, int] = {}
        draw_w = view_w
        for fsize in (10, 9, 8):
            fnt = tkfont.Font(root=self.root, family="Consolas", size=fsize, weight="bold")
            widths = {id(node): max(fnt.measure(node.label) + 22, 52) for row in levels for node in row}
            max_row_w = max(
                sum(widths[id(n)] for n in row) + gap * max(len(row) - 1, 0) + 2 * side_pad
                for row in levels
            )
            chosen_font_size = fsize
            measured_widths = widths
            draw_w = max(view_w, max_row_w)
            if max_row_w <= view_w:
                break

        self.canvas.configure(scrollregion=(0, 0, draw_w, view_h))
        pad_y = 66
        usable_h = max(view_h - 2 * pad_y, 120)
        denom_y = max(len(levels) - 1, 1)
        pos: dict[int, tuple[float, float, float]] = {}

        for d, row in enumerate(levels):
            y = pad_y + (d / denom_y) * usable_h if len(levels) > 1 else view_h / 2.0
            row_widths = [measured_widths[id(n)] for n in row]
            total_boxes = sum(row_widths)
            extra = max(draw_w - 2 * side_pad - total_boxes, gap * max(len(row) - 1, 0))
            step_gap = extra / (len(row) + 1)
            cursor = side_pad + step_gap
            for node, bw in zip(row, row_widths):
                cx = cursor + bw / 2.0
                pos[id(node)] = (cx, y, float(bw))
                cursor += bw + step_gap

        # Draw edges
        for row in levels:
            for node in row:
                x1, y1, _ = pos[id(node)]
                for ch in node.children:
                    x2, y2, _ = pos[id(ch)]
                    self.canvas.create_line(x1, y1 + 18, x2, y2 - 18, fill="#475569", width=2)

        # Draw multi-key page boxes
        for row in levels:
            for node in row:
                cx, cy, bw = pos[id(node)]
                fill_map = {"bnode": "#1e293b", "active": "#0c4a6e", "warn": "#451a03", "ok": "#14532d"}
                out_map = {"bnode": "#64748b", "active": ACCENT, "warn": AMBER, "ok": GREEN}
                fill = fill_map.get(node.style, "#1e293b")
                out = out_map.get(node.style, "#64748b")
                self.canvas.create_rectangle(cx - bw / 2, cy - 18, cx + bw / 2, cy + 18, fill=fill, outline=out, width=2)
                self.canvas.create_text(cx, cy, text=node.label, fill=TEXT_MAIN, font=("Consolas", chosen_font_size, "bold"))
