"""Section 4: Data Structure Inspector (Blueprint v4 Sections 5.1, 6, 13.3).

Features full interactive C++ engine inspection for Member B's four structures:
  1. Binary Search Tree (BST)
  2. AVL Tree (catalogue + interactive LL/RR/LR/RL rotation sandbox)
  3. Max Heap (array representation + live extractMax simulation)
  4. Prerequisite Graph (adjacency list, BFS, DFS, and prerequisite chain)
Plus live CSV-backed views for Member A's four structures (Hash Table, Linked List, Stack, Circular Queue)
so all eight instructor-required structures can be demonstrated in the viva.
"""

from __future__ import annotations
import html
import streamlit as st
from engine_client import (
    EngineError,
    inspect_avl_catalogue,
    inspect_avl_rotations,
    inspect_bst,
    inspect_graph,
    inspect_heap,
    load_revision_tasks,
    load_students,
    get_performance,
)


def render_inspector(student: dict) -> None:
    student_id = student["student_id"]
    st.title("Data Structure Inspector")
    st.caption("Inspect live states and run core operations directly against the C++ data structures.")

    structure = st.selectbox(
        "Select Data Structure to Inspect",
        [
            "1. Binary Search Tree (BST) — Quiz Score Index [Member B]",
            "2. AVL Tree — Balanced Topic Catalogue & Rotations [Member B]",
            "3. Max Heap — Revision Priority Queue [Member B]",
            "4. Directed Graph — Topic Prerequisites, BFS & DFS [Member B]",
            "5. Hash Table (Chaining) — Student Directory [Member A]",
            "6. Singly Linked List — Chronological Quiz History [Member A]",
            "7. Stack (Array) — Undo Revision Actions [Member A]",
            "8. Circular Queue (Array) — FIFO Revision Tasks [Member A]",
        ],
    )

    st.markdown("---")

    if structure.startswith("1."):
        _render_bst_inspector(student_id)
    elif structure.startswith("2."):
        _render_avl_inspector()
    elif structure.startswith("3."):
        _render_heap_inspector(student_id)
    elif structure.startswith("4."):
        _render_graph_inspector()
    elif structure.startswith("5."):
        _render_hashtable_inspector()
    elif structure.startswith("6."):
        _render_linkedlist_inspector(student_id)
    elif structure.startswith("7."):
        _render_stack_inspector()
    elif structure.startswith("8."):
        _render_queue_inspector(student_id)


def _render_bst_inspector(student_id: str) -> None:
    st.subheader("Binary Search Tree (BST) — Quiz Score Index")
    st.caption("Job: Indexes quiz attempts by percentage score so LearnSmart can run sorted traversals and score-range queries in O(h) time.")

    c1, c2 = st.columns(2)
    low = c1.slider("Range Query Lower Bound (%)", 0, 100, 30)
    high = c2.slider("Range Query Upper Bound (%)", 0, 100, 70)
    if low > high:
        low, high = high, low

    try:
        data = inspect_bst(student_id, low, high)
    except EngineError as err:
        st.error(str(err))
        return

    m1, m2, m3, m4 = st.columns(4)
    m1.metric("BST Nodes", data["size"])
    m2.metric("Tree Height", data["height"])
    m3.metric("Min Score", f"{data['min_percent']:.0f}%" if data["has_min"] else "—")
    m4.metric("Max Score", f"{data['max_percent']:.0f}%" if data["has_max"] else "—")

    st.markdown("**Inorder Traversal (Sorted Ascending by Score):**")
    inorder = data.get("inorder", [])
    if inorder:
        pills = " → ".join(
            f'<span class="ls-node-pill">{item["percent"]:.0f}% ({html.escape(item["topic_id"])})</span>'
            for item in inorder
        )
        st.markdown(f'<div class="ls-mono-box">{pills}</div>', unsafe_allow_html=True)
    else:
        st.info("BST is empty for this student. Take a quiz to insert score nodes.")

    st.markdown(f"**Range Query Results [{low}% – {high}%]:**")
    rq = data.get("range_query", [])
    if rq:
        pills = " ".join(
            f'<span class="ls-node-pill ls-node-pill-active">Attempt #{item["attempt_id"]}: {html.escape(item["topic_id"])} ({item["percent"]:.0f}%)</span>'
            for item in rq
        )
        st.markdown(f'<div class="ls-mono-box">{pills}</div>', unsafe_allow_html=True)
    else:
        st.caption("No quiz attempts fall inside the selected score range.")


def _render_avl_inspector() -> None:
    st.subheader("AVL Tree — Self-Balancing Topic Catalogue & Rotation Demo")
    st.caption("Job: Stores the topic catalogue in balanced alphabetical order (balance factor ∈ {-1, 0, +1}) using LL, RR, LR, and RL rotations.")

    mode = st.radio(
        "Inspection Mode",
        ["Live Topic Catalogue (data/topics.csv)", "Interactive Rotation Lab (LL / RR / LR / RL)"],
        horizontal=True,
    )

    if mode.startswith("Live"):
        try:
            data = inspect_avl_catalogue()
        except EngineError as err:
            st.error(str(err))
            return

        m1, m2 = st.columns(2)
        m1.metric("Total Catalogue Topics", data["size"])
        m2.metric("AVL Tree Height", data["height"])

        st.markdown("**Inorder Traversal with Node Balance Factors:**")
        pills = " ".join(
            f'<span class="ls-node-pill">{html.escape(n["id"])} [bf={n["balance_factor"]:+d}]</span>'
            for n in data.get("inorder", [])
        )
        st.markdown(f'<div class="ls-mono-box">{pills}</div>', unsafe_allow_html=True)
    else:
        preset = st.selectbox(
            "Choose a Rotation Case Preset",
            [
                "LL Rotation (Insert: c, b, a)",
                "RR Rotation (Insert: a, b, c)",
                "LR Double Rotation (Insert: c, a, b)",
                "RL Double Rotation (Insert: a, c, b)",
                "7-Key Ascending Insert (a, b, c, d, e, f, g)",
            ],
        )
        preset_map = {
            "LL": ["c", "b", "a"],
            "RR": ["a", "b", "c"],
            "LR": ["c", "a", "b"],
            "RL": ["a", "c", "b"],
            "7-": ["a", "b", "c", "d", "e", "f", "g"],
        }
        default_seq = ",".join(preset_map[preset[:2]])
        custom_seq = st.text_input("Or enter comma-separated keys to insert:", value=default_seq)
        keys = [k.strip() for k in custom_seq.split(",") if k.strip()]

        if keys:
            try:
                res = inspect_avl_rotations(keys)
            except EngineError as err:
                st.error(str(err))
                return

            st.markdown("**Step-by-Step Insertion & Rotation Log (from C++ `AVLTree::lastRotations()`):**")
            for step in res.get("steps", []):
                rots = ", ".join(step["rotations"]) if step["rotations"] else "None (already balanced)"
                badge_cls = "ls-badge-needs" if step["rotations"] else "ls-badge-strong"
                st.markdown(
                    f"""
                    <div class="ls-card" style="padding: 10px 14px; margin-bottom: 8px;">
                      <code>insert("{html.escape(step['key'])}")</code> &rarr;
                      <span class="ls-badge {badge_cls}">Rotation: {html.escape(rots)}</span>
                      <span class="ls-muted">Tree Height: {step['height']}</span>
                    </div>
                    """,
                    unsafe_allow_html=True,
                )

            st.markdown("**Resulting Balanced Inorder Traversal:**")
            pills = " → ".join(
                f'<span class="ls-node-pill ls-node-pill-active">{html.escape(n["id"])} (bf={n["balance_factor"]:+d})</span>'
                for n in res.get("inorder", [])
            )
            st.markdown(f'<div class="ls-mono-box">{pills}</div>', unsafe_allow_html=True)


def _render_heap_inspector(student_id: str) -> None:
    st.subheader("Max Heap (Array-Backed) — Revision Priority Ranking")
    st.caption("Job: Ranks topics by revision priority (100 − average score) in an array where parent ≥ children, extracting the most urgent topic in O(log n).")

    extract_cnt = st.session_state.get("heap_extract_count", 0)
    b1, b2 = st.columns(2)
    with b1:
        if st.button("Extract Max Priority Topic (`extractMax`)", type="primary"):
            st.session_state["heap_extract_count"] = extract_cnt + 1
            st.rerun()
    with b2:
        if st.button("Reset Heap"):
            st.session_state["heap_extract_count"] = 0
            st.rerun()

    try:
        data = inspect_heap(student_id, st.session_state.get("heap_extract_count", 0))
    except EngineError as err:
        st.error(str(err))
        return

    extracted = data.get("extracted", [])
    if extracted:
        st.success(
            "Extracted in priority order: "
            + " → ".join(f"{e['topic_id']} ({e['priority']:.0f})" for e in extracted)
        )

    rem = data.get("remaining_array", [])
    st.markdown(f"**Current Heap Array (`size = {len(rem)}`, `isValidHeap = {data['is_valid']}`):**")
    if rem:
        cells = []
        for item in rem:
            idx = item["index"]
            active = "ls-node-pill-active" if idx == 0 else ""
            role = "ROOT / MAX" if idx == 0 else f"idx {idx}"
            cells.append(
                f'<span class="ls-node-pill {active}">[{role}] {html.escape(item["topic_id"])}: {item["priority"]:.0f}</span>'
            )
        st.markdown(f'<div class="ls-mono-box">{" ".join(cells)}</div>', unsafe_allow_html=True)
    else:
        st.info("All items have been extracted from the Max Heap. Click Reset Heap to rebuild.")


def _render_graph_inspector() -> None:
    st.subheader("Directed Graph (Adjacency List) — Prerequisites, BFS & DFS")
    st.caption("Job: Models prerequisite edges (A → B means A must be studied before B) and computes prerequisite chains, BFS, and DFS.")

    try:
        cat = inspect_avl_catalogue()
        topic_ids = [t["id"] for t in cat.get("inorder", [])]
    except EngineError as err:
        st.error(str(err))
        return

    c1, c2 = st.columns(2)
    start_node = c1.selectbox("BFS / DFS Traversal Start Vertex", topic_ids, index=topic_ids.index("arrays") if "arrays" in topic_ids else 0)
    target_node = c2.selectbox("Target Topic for Prerequisite Chain", topic_ids, index=topic_ids.index("avl_trees") if "avl_trees" in topic_ids else 0)

    try:
        gdata = inspect_graph(start_node, target_node)
    except EngineError as err:
        st.error(str(err))
        return

    m1, m2 = st.columns(2)
    m1.metric("Vertices (Topics)", gdata["vertex_count"])
    m2.metric("Directed Prerequisite Edges", gdata["edge_count"])

    st.markdown(f"**Study Order Required Before `{target_node}` (`prerequisiteChain`):**")
    chain = gdata.get("prerequisite_chain", [])
    if chain:
        pills = " → ".join(f'<span class="ls-node-pill ls-node-pill-active">{html.escape(x)}</span>' for x in chain)
        st.markdown(f'<div class="ls-mono-box">{pills} → <strong>{html.escape(target_node)}</strong></div>', unsafe_allow_html=True)
    else:
        st.caption(f"`{target_node}` has no prerequisites.")

    col_bfs, col_dfs = st.columns(2)
    with col_bfs:
        st.markdown(f"**BFS Traversal from `{start_node}`:**")
        bfs_pills = " → ".join(f'<span class="ls-node-pill">{html.escape(x)}</span>' for x in gdata.get("bfs", []))
        st.markdown(f'<div class="ls-mono-box">{bfs_pills}</div>', unsafe_allow_html=True)
    with col_dfs:
        st.markdown(f"**DFS Traversal from `{start_node}`:**")
        dfs_pills = " → ".join(f'<span class="ls-node-pill">{html.escape(x)}</span>' for x in gdata.get("dfs", []))
        st.markdown(f'<div class="ls-mono-box">{dfs_pills}</div>', unsafe_allow_html=True)

    st.markdown("**Adjacency List (`prerequisite -> dependents`):**")
    st.code(gdata.get("adjacency_text", ""), language="text")


def _render_hashtable_inspector() -> None:
    st.subheader("Hash Table (Chaining) — Student Records [Member A]")
    st.caption("Job: Maps student_id to student profile in O(1) average time using modulo bucketing and linked chains for collisions.")
    students = load_students()
    bucket_count = 5
    buckets = {i: [] for i in range(bucket_count)}
    for s in students:
        h = sum(ord(ch) for ch in s["student_id"]) % bucket_count
        buckets[h].append(f"{s['student_id']} ({s['name']})")

    lines = []
    for b, items in buckets.items():
        chain = " -> ".join(items) if items else "NULL"
        lines.append(f"Bucket [{b}]: {chain}")
    st.code("\n".join(lines), language="text")


def _render_linkedlist_inspector(student_id: str) -> None:
    st.subheader("Singly Linked List — Chronological Quiz History [Member A]")
    st.caption("Job: Appends each new quiz attempt at the tail to preserve chronological order.")
    try:
        perf = get_performance(student_id)
        attempts = perf.get("attempts", [])
    except EngineError as err:
        st.error(str(err))
        return

    if not attempts:
        st.info("Head -> NULL (no attempts recorded yet).")
        return

    nodes = " -> ".join(
        f"[#{a['attempt_id']} | {a['topic_id']} | {a['percent']:.0f}%]" for a in attempts
    )
    st.code(f"HEAD -> {nodes} -> NULL", language="text")


def _render_stack_inspector() -> None:
    st.subheader("Stack (Array) — Undo Revision Actions [Member A]")
    st.caption("Job: Stores completed revision actions in LIFO order so the most recent completion can be undone.")
    undo_stack = st.session_state.get("revision_undo_stack", [])
    if not undo_stack:
        st.info("Undo Stack is currently empty. Complete a task from the Dashboard to push onto the stack.")
        return
    lines = [f"TOP -> Task #{item['task_id']}: {item['topic_id']}" if i == len(undo_stack) - 1 else f"       Task #{item['task_id']}: {item['topic_id']}" for i, item in enumerate(reversed(undo_stack))]
    st.code("\n".join(lines), language="text")


def _render_queue_inspector(student_id: str) -> None:
    st.subheader("Circular Queue (Array) — Pending Revision Tasks [Member A]")
    st.caption("Job: Keeps pending revision tasks in FIFO order with circular array wraparound.")
    tasks = [t for t in load_revision_tasks(student_id) if t.get("status") == "Pending"]
    if not tasks:
        st.info("Circular Queue is empty (front = -1, rear = -1).")
        return
    pills = " | ".join(
        f'<span class="ls-node-pill {"ls-node-pill-active" if i == 0 else ""}">[{i}] {html.escape(t["topic_id"])}</span>'
        for i, t in enumerate(tasks)
    )
    st.markdown(f'<div class="ls-mono-box">FRONT = 0, REAR = {len(tasks) - 1}<br/><br/>{pills}</div>', unsafe_allow_html=True)
