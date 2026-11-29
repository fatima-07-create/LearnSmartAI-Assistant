"""Section 1: Dashboard (Blueprint v4 Section 5 & Section 13.3)."""

from __future__ import annotations
import html
import pandas as pd
import streamlit as st
from engine_client import (
    EngineError,
    add_revision_task,
    complete_next_revision_task,
    get_performance,
    get_recommendations,
    load_revision_tasks,
    restore_revision_task,
)
from views.ui_helpers import band_badge_html, trend_badge_html


def render_dashboard(student: dict) -> None:
    student_id = student["student_id"]
    st.title("Student Dashboard")
    st.caption(f"Performance overview and study priorities for {student['name']} ({student_id})")

    try:
        perf_data = get_performance(student_id)
        rec_data = get_recommendations(student_id, limit=3)
    except EngineError as err:
        st.error(f"C++ Engine Error: {err}")
        return

    quiz_count = perf_data.get("quiz_count", 0)
    overall_avg = perf_data.get("overall_average", 0.0)
    topics = perf_data.get("topics", [])
    attempts = perf_data.get("attempts", [])
    recs = rec_data.get("recommendations", [])
    tasks = load_revision_tasks(student_id)
    pending_tasks = [t for t in tasks if t.get("status") == "Pending"]

    weak_topics = [
        t for t in topics if t.get("attempted") and t.get("band") in ("Weak", "Needs Improvement")
    ]

    # Top metric cards (Blueprint Section 13.3)
    c1, c2, c3, c4 = st.columns(4)
    c1.metric("Quizzes Taken", quiz_count)
    c2.metric("Overall Average", f"{overall_avg:.1f}%" if quiz_count else "—")
    c3.metric("Topics Needing Revision", len(weak_topics))
    c4.metric("Pending Revision Tasks", len(pending_tasks))

    st.markdown("---")

    # Empty state before first quiz (Blueprint Section 5.2 & 13.4)
    if quiz_count == 0:
        st.info("Take your first quiz to see your learning progress and personalized recommendations.")
        return

    # Next Recommended Topic Highlight Card
    st.subheader("Next Recommended Topic")
    if recs:
        top_rec = recs[0]
        prereq_tag = (
            '<span class="ls-badge ls-badge-needs">Prerequisite First</span>'
            if top_rec.get("is_prerequisite")
            else '<span class="ls-badge ls-badge-good">Direct Focus</span>'
        )
        st.markdown(
            f"""
            <div class="ls-card">
              <div class="ls-card-title">{html.escape(top_rec['topic_name'])} {prereq_tag}</div>
              <p style="margin: 6px 0 0 0;">{html.escape(top_rec['reason'])}</p>
            </div>
            """,
            unsafe_allow_html=True,
        )
        if st.button("Add Top Recommendation to Revision Queue", type="primary", key="dash_add_top"):
            added = add_revision_task(student_id, top_rec["topic_id"], priority=80)
            if added:
                st.success(f"Added {top_rec['topic_name']} to your revision queue.")
                st.rerun()
            else:
                st.warning(f"{top_rec['topic_name']} is already in your pending revision queue.")
    else:
        st.success("All attempted topics are in the Strong band! Keep practising to stay sharp.")

    # Single clean chart for topic performance (Blueprint Section 5.2)
    col_chart, col_weak = st.columns([3, 2])
    with col_chart:
        st.subheader("Topic Average Scores (%)")
        attempted_rows = [
            {"Topic": t["topic_name"], "Average (%)": round(t["average"], 1)}
            for t in topics
            if t.get("attempted")
        ]
        if attempted_rows:
            df_chart = pd.DataFrame(attempted_rows).set_index("Topic")
            st.bar_chart(df_chart, color="#0F766E")
        else:
            st.caption("No topic scores yet.")

    with col_weak:
        st.subheader("Topics Requiring Attention")
        if weak_topics:
            for wt in weak_topics:
                st.markdown(
                    f"""
                    <div class="ls-card" style="padding: 12px 14px;">
                      <div style="font-weight: 700; color: #172554;">{html.escape(wt['topic_name'])}</div>
                      <div style="margin-top: 4px;">
                        {band_badge_html(wt['band'])} {trend_badge_html(wt['trend'])}
                        <span class="ls-muted">Avg: {wt['average']:.0f}%</span>
                      </div>
                    </div>
                    """,
                    unsafe_allow_html=True,
                )
        else:
            st.success("No weak or needs-improvement topics right now.")

    # Recent Progress & Revision Queue Snapshot
    col_hist, col_rev = st.columns(2)
    with col_hist:
        st.subheader("Recent Quiz Attempts")
        topic_lookup = {t["topic_id"]: t["topic_name"] for t in topics}
        recent = list(reversed(attempts[-6:]))
        df_hist = pd.DataFrame(
            [
                {
                    "Attempt": f"#{a['attempt_id']}",
                    "Topic": topic_lookup.get(a["topic_id"], a["topic_id"]),
                    "Score": f"{a['score']}/{a['total_marks']} ({a['percent']:.0f}%)",
                    "Date": a["date"],
                }
                for a in recent
            ]
        )
        st.dataframe(df_hist, use_container_width=True, hide_index=True)

    with col_rev:
        st.subheader("Revision Queue (FIFO + Undo)")
        if pending_tasks:
            for idx, task in enumerate(pending_tasks):
                prefix = "FRONT -> " if idx == 0 else f"#{idx + 1} "
                st.markdown(
                    f"""
                    <div class="ls-card" style="padding: 10px 14px; margin-bottom: 8px;">
                      <span style="font-family: Consolas, monospace; font-weight: 700; color: #0F766E;">{prefix}</span>
                      <strong>{html.escape(task['topic_id'])}</strong>
                      <span class="ls-muted">(Priority: {html.escape(str(task.get('priority', 50)))})</span>
                    </div>
                    """,
                    unsafe_allow_html=True,
                )
        else:
            st.caption("Your revision queue is currently empty.")

        b1, b2 = st.columns(2)
        with b1:
            if st.button("Complete Next Task (Dequeue)", disabled=not pending_tasks, key="dash_deq"):
                done = complete_next_revision_task(student_id)
                if done:
                    undo_stack = st.session_state.setdefault("revision_undo_stack", [])
                    undo_stack.append(done)
                    st.success(f"Completed revision task: {done['topic_id']}")
                    st.rerun()
        with b2:
            undo_stack = st.session_state.get("revision_undo_stack", [])
            if st.button("Undo Last Completion (Pop)", disabled=not undo_stack, key="dash_undo"):
                last_task = undo_stack.pop()
                restore_revision_task(last_task["task_id"])
                st.info(f"Restored {last_task['topic_id']} back to Pending.")
                st.rerun()
