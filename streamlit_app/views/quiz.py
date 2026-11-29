"""Section 2: Quiz Workflow (Member B Core Deliverable - Blueprint v4 Sections 5 & 6)."""

from __future__ import annotations
import html
import streamlit as st
from engine_client import (
    EngineError,
    add_revision_task,
    get_question_csv_path,
    get_topics,
    load_questions,
    save_quiz_attempt,
    score_quiz_cpp,
)
from views.ui_helpers import band_badge_html


def render_quiz(student: dict) -> None:
    student_id = student["student_id"]
    st.title("Topic Quiz")
    st.caption("Select a data structure topic and difficulty level, answer MCQs one by one, and save your score to the C++ engine.")

    try:
        topics_resp = get_topics()
        topics = topics_resp.get("topics", [])
    except EngineError as err:
        st.error(f"C++ Engine Error: {err}")
        return

    # Clean topic names only (no Beginner/Intermediate/Advanced tags next to topic name)
    topic_options = {t["topic_name"]: t for t in topics}
    default_idx = 0
    for i, name in enumerate(topic_options.keys()):
        if name == "Binary Search Trees":
            default_idx = i
            break

    col_sel1, col_sel2, col_btn = st.columns([3, 2, 2])
    with col_sel1:
        selected_name = st.selectbox("Choose Topic", list(topic_options.keys()), index=default_idx)
    selected_topic = topic_options[selected_name]
    topic_id = selected_topic["topic_id"]

    with col_sel2:
        difficulty = st.selectbox("Difficulty Level", ["Easy", "Medium", "Hard", "All"], index=0)

    questions = load_questions(topic_id=topic_id, difficulty=difficulty)
    loaded_csv = get_question_csv_path(topic_id, difficulty)

    with col_btn:
        st.markdown("<div style='height: 28px;'></div>", unsafe_allow_html=True)
        start_clicked = st.button("Start / Reset Quiz", type="primary", use_container_width=True)

    st.caption(f"Loaded question bank: `data/{loaded_csv.name}` ({len(questions)} questions)")

    quiz_key = f"{topic_id}_{difficulty}"
    if start_clicked or st.session_state.get("active_quiz_key") != quiz_key:
        st.session_state["active_quiz_key"] = quiz_key
        st.session_state["quiz_index"] = 0
        st.session_state["quiz_answers"] = {}
        st.session_state["quiz_submitted"] = False
        st.session_state["quiz_result"] = None

    if not questions:
        st.warning(
            f"No questions found in `data/{loaded_csv.name}` for **{selected_topic['topic_name']}** ({difficulty}). "
            "Try selecting **Binary Search Trees**, **AVL Trees**, **Heaps**, or **Graphs**."
        )
        return

    total_q = len(questions)
    answers_map = st.session_state.setdefault("quiz_answers", {})

    # Submitted State: Show C++ scoreQuiz() result + detailed explanations
    if st.session_state.get("quiz_submitted") and st.session_state.get("quiz_result"):
        res = st.session_state["quiz_result"]
        st.markdown("---")
        st.subheader("Quiz Results")
        m1, m2, m3 = st.columns(3)
        m1.metric("Marks Obtained", f"{res['score']} / {res['total_marks']}")
        m2.metric("Percentage", f"{res['percent']:.1f}%")
        m3.metric("Performance Band", res["band"])

        st.markdown(
            f"""
            <div class="ls-card">
              <div class="ls-card-title">{html.escape(selected_topic['topic_name'])} ({html.escape(difficulty)}) {band_badge_html(res['band'])}</div>
              <p class="ls-muted" style="margin: 4px 0 0 0;">
                Scored via C++ <code>scoreQuiz()</code> from <code>data/{html.escape(loaded_csv.name)}</code> and saved as Attempt #{res['attempt_id']} in <code>quiz_results.csv</code>.
              </p>
            </div>
            """,
            unsafe_allow_html=True,
        )

        if res["band"] in ("Weak", "Needs Improvement"):
            if st.button("Add Topic to Revision Queue", type="primary", key="quiz_add_rev"):
                priority = max(10, int(round(100 - res["percent"])))
                if add_revision_task(student_id, topic_id, priority=priority):
                    st.success(f"Added {selected_topic['topic_name']} to your revision queue.")
                else:
                    st.info("This topic is already in your pending revision queue.")

        st.subheader("Answer Review & Explanations")
        for idx, q in enumerate(questions):
            user_ans = answers_map.get(idx, "—")
            correct = q["correct_option"].strip().upper()
            is_right = user_ans == correct
            status_badge = (
                '<span class="ls-badge ls-badge-strong">Correct</span>'
                if is_right
                else f'<span class="ls-badge ls-badge-weak">Incorrect (Correct: {html.escape(correct)})</span>'
            )
            diff_badge = f'<span class="ls-badge ls-badge-neutral">{html.escape(q["difficulty"].title())}</span>'
            st.markdown(
                f"""
                <div class="ls-card">
                  <div style="margin-bottom: 6px;"><strong>Q{idx + 1}.</strong> {diff_badge} {status_badge}</div>
                  <div style="font-weight: 600; margin-bottom: 6px;">{html.escape(q['question_text'])}</div>
                  <div class="ls-muted">Your answer: <strong>{html.escape(user_ans)}</strong> | Correct answer: <strong>{html.escape(correct)}</strong></div>
                  <div style="margin-top: 8px; color: #1E293B;"><em>Explanation:</em> {html.escape(q.get('explanation', ''))}</div>
                </div>
                """,
                unsafe_allow_html=True,
            )
        return

    # Active Quiz State: One question per screen + progress indicator
    idx = st.session_state.get("quiz_index", 0)
    idx = max(0, min(idx, total_q - 1))
    st.session_state["quiz_index"] = idx
    q = questions[idx]

    answered_count = len(answers_map)
    st.progress((idx + 1) / total_q, text=f"Question {idx + 1} of {total_q}  |  Answered: {answered_count}/{total_q}")

    diff_label = q.get("difficulty", "medium").title()
    st.markdown(
        f"""
        <div class="ls-card">
          <div style="margin-bottom: 8px;">
            <span class="ls-badge ls-badge-neutral">Question {idx + 1} / {total_q}</span>
            <span class="ls-badge ls-badge-good">{html.escape(diff_label)}</span>
          </div>
          <div class="ls-card-title" style="font-size: 1.15rem;">{html.escape(q['question_text'])}</div>
        </div>
        """,
        unsafe_allow_html=True,
    )

    options = [
        f"A. {q['option_a']}",
        f"B. {q['option_b']}",
        f"C. {q['option_c']}",
        f"D. {q['option_d']}",
    ]
    saved_letter = answers_map.get(idx)
    preselect = {"A": 0, "B": 1, "C": 2, "D": 3}.get(saved_letter, None)

    choice = st.radio(
        "Select your answer:",
        options,
        index=preselect,
        key=f"radio_{quiz_key}_{idx}",
    )
    if choice:
        answers_map[idx] = choice[0]

    nav1, nav2, nav3 = st.columns([1, 1, 2])
    with nav1:
        if st.button("Previous", disabled=(idx == 0), use_container_width=True):
            st.session_state["quiz_index"] = idx - 1
            st.rerun()
    with nav2:
        if st.button("Next", disabled=(idx == total_q - 1), use_container_width=True):
            st.session_state["quiz_index"] = idx + 1
            st.rerun()
    with nav3:
        if st.button("Submit Quiz", type="primary", use_container_width=True):
            answer_key = [item["correct_option"].strip().upper() for item in questions]
            user_answers = [answers_map.get(i, "X") for i in range(total_q)]
            try:
                scored = score_quiz_cpp(answer_key, user_answers)
                attempt_id = save_quiz_attempt(student_id, topic_id, scored["score"], scored["total_marks"])
                scored["attempt_id"] = attempt_id
                st.session_state["quiz_result"] = scored
                st.session_state["quiz_submitted"] = True
                st.rerun()
            except EngineError as err:
                st.error(f"Could not score quiz via C++ engine: {err}")
