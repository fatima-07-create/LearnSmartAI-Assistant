
"""Section 3: Learning Recommendations (Member B Core Deliverable - Blueprint v4 Sections 4, 5, 6)."""

from __future__ import annotations
import html
import streamlit as st
from engine_client import (
    EngineError,
    add_revision_task,
    get_performance,
    get_recommendations,
    load_learning_resources,
    load_tutor_notes,
)
from views.ui_helpers import band_badge_html, trend_badge_html


def render_recommendations(student: dict) -> None:
    student_id = student["student_id"]
    st.title("Learning Recommendations")
    st.caption(
        "Prerequisite-aware study plan powered by Member B's C++ Max Heap (priority = 100 − average) and Directed Prerequisite Graph."
    )

    try:
        perf_resp = get_performance(student_id)
        rec_resp = get_recommendations(student_id, limit=6)
    except EngineError as err:
        st.error(f"C++ Engine Error: {err}")
        return

    if perf_resp.get("quiz_count", 0) == 0:
        st.info("Take your first quiz to unlock prerequisite-aware recommendations, tutor notes, and resources.")
        return

    perf_by_id = {t["topic_id"]: t for t in perf_resp.get("topics", [])}
    recs = rec_resp.get("recommendations", [])
    heap_order = rec_resp.get("heap_order", [])

    with st.expander("How the C++ Recommender ranked your topics (Max Heap Priority Order)", expanded=False):
        st.caption("Priority = 100 − average score (unattempted topics receive priority 50). Graph prerequisites are placed before dependent topics.")
        pills = " ".join(
            f'<span class="ls-node-pill">{html.escape(h["topic_id"])}: {h["priority"]:.0f}</span>'
            for h in heap_order
        )
        st.markdown(f'<div class="ls-mono-box">{pills}</div>', unsafe_allow_html=True)

    if not recs:
        st.success("Great job! All your attempted topics are currently Strong. Take another quiz to test advanced topics.")
        return

    for rank, rec in enumerate(recs, start=1):
        tid = rec["topic_id"]
        tname = rec["topic_name"]
        tperf = perf_by_id.get(tid, {})
        band = tperf.get("band", "Not attempted")
        trend = tperf.get("trend", "")
        prereqs = rec.get("prerequisites", [])

        role_badge = (
            '<span class="ls-badge ls-badge-needs">Prerequisite Blocker — Study First</span>'
            if rec.get("is_prerequisite")
            else '<span class="ls-badge ls-badge-good">Recommended Revision Topic</span>'
        )
        prereq_line = (
            "Prerequisite chain: " + " → ".join(prereqs) + f" → {tid}"
            if prereqs
            else "Prerequisite chain: None (foundational topic)"
        )

        st.markdown(
            f"""
            <div class="ls-card">
              <div style="display:flex; justify-content:space-between; align-items:center; flex-wrap:wrap; gap:8px;">
                <div class="ls-card-title" style="margin:0;">#{rank}. {html.escape(tname)}</div>
                <div>{role_badge} {band_badge_html(band)} {trend_badge_html(trend)}</div>
              </div>
              <p style="margin: 10px 0 6px 0; font-size: 1.0rem;"><strong>Why recommended:</strong> {html.escape(rec['reason'])}</p>
              <div class="ls-muted" style="font-family: Consolas, monospace;">{html.escape(prereq_line)}</div>
            </div>
            """,
            unsafe_allow_html=True,
        )

        col_act, col_note = st.columns([1, 3])
        with col_act:
            prio = max(10, int(round(100 - tperf.get("average", 50)))) if tperf.get("attempted") else 50
            if st.button("Add to Revision Queue", key=f"rec_add_{tid}_{rank}", type="primary", use_container_width=True):
                if add_revision_task(student_id, tid, priority=prio):
                    st.success(f"Added {tname} to revision queue.")
                else:
                    st.warning(f"{tname} is already pending in your revision queue.")

        with col_note:
            with st.expander(f"Study Notes, Worked Example & Curated Resources for {tname}", expanded=(rank == 1)):
                notes = load_tutor_notes(tid)
                if notes:
                    st.markdown(f"**Summary:** {notes['summary']}")
                    st.markdown("**Key Points:**")
                    for pt in notes["key_points"].split(";"):
                        if pt.strip():
                            st.markdown(f"- {pt.strip()}")
                    st.info(f"**Worked Example:** {notes['worked_example']}")
                    st.warning(f"**Common Mistakes:** {notes['common_mistakes']}")
                    st.markdown("**Practice Questions:**")
                    for pq in notes["practice_questions"].split("|"):
                        if pq.strip():
                            st.markdown(f"- {pq.strip()}")
                else:
                    st.caption("No tutor notes entry found for this topic.")

                resources = load_learning_resources(tid)
                if resources:
                    st.markdown("**Curated Learning Resources:**")
                    for res in resources:
                        st.markdown(f"- [{res['resource_title']}]({res['resource_url']}) *({res['resource_type']})*")