

from __future__ import annotations
from pathlib import Path
import streamlit as st
from engine_client import (
    EngineError,
    load_students,
    ping_engine,
    register_student,
)
from views.dashboard import render_dashboard
from views.inspector import render_inspector
from views.quiz import render_quiz
from views.recommendations import render_recommendations

st.set_page_config(
    page_title="LearnSmart — Personalized DS Assistant",
    page_icon="📘",
    layout="wide",
    initial_sidebar_state="expanded",
)

# Load unified theme CSS once (Blueprint Section 13.6)
CSS_PATH = Path(__file__).resolve().parent / "theme" / "style.css"
if CSS_PATH.exists():
    st.markdown(f"<style>{CSS_PATH.read_text(encoding='utf-8')}</style>", unsafe_allow_html=True)

# Sidebar branding, student login/registration, and 4-section navigation (Blueprint Section 13.3)
with st.sidebar:
    st.markdown("## LearnSmart")
    st.caption("Data Structures Personalized Learning Assistant")
    st.markdown("---")

    students = load_students()
    student_map = {f"{s['student_id']} — {s['name']}": s for s in students}
    selected_student_label = st.selectbox("Active Student", list(student_map.keys()))
    active_student = student_map[selected_student_label]

    with st.expander("Register New Student"):
        new_id = st.text_input("Student ID (e.g. S104)", key="reg_id")
        new_name = st.text_input("Full Name", key="reg_name")
        new_email = st.text_input("Email (optional)", key="reg_email")
        if st.button("Register Student", use_container_width=True):
            if register_student(new_id, new_name, new_email):
                st.success(f"Registered {new_name} ({new_id}).")
                st.rerun()
            else:
                st.error("Provide a unique Student ID and Name.")

    st.markdown("---")
    section = st.radio(
        "Navigation",
        [
            "Dashboard",
            "Quiz",
            "Learning Recommendations",
            "Data Structure Inspector",
        ],
        label_visibility="collapsed",
    )

    st.markdown("---")
    try:
        status = ping_engine()
        st.caption(
            f"C++ Engine: Connected ({status['topics_loaded']} topics, {status['edges_loaded']} edges)"
        )
    except EngineError as err:
        st.error(f"C++ Engine Offline: {err}")

if section == "Dashboard":
    render_dashboard(active_student)
elif section == "Quiz":
    render_quiz(active_student)
elif section == "Learning Recommendations":
    render_recommendations(active_student)
elif section == "Data Structure Inspector":
    render_inspector(active_student)