"""Python bridge to Member B's C++ engine (`bin/engine_b`).

Communicates via structured JSON commands (see `docs/PROTOCOL.md`).
If the C++ binary is not compiled yet, automatically attempts to build it
with `make` or `g++`, and provides clear diagnostics if compilation fails.
"""

from __future__ import annotations

import csv
import json
import os
import shutil
import subprocess
from datetime import date
from pathlib import Path
from typing import Any, Dict, List, Optional

PROJECT_ROOT = Path(__file__).resolve().parent.parent
DATA_DIR = PROJECT_ROOT / "data"
BIN_PATH = PROJECT_ROOT / "bin" / ("engine_b.exe" if os.name == "nt" else "engine_b")
SRC_ENGINE = PROJECT_ROOT / "src" / "engine_b.cpp"


class EngineError(RuntimeError):
    """Raised when the C++ engine cannot be built or returns an error."""


def ensure_engine_built() -> Path:
    """Ensure `bin/engine_b` exists and is newer than `src/engine_b.cpp`."""
    needs_build = not BIN_PATH.exists()
    if not needs_build and SRC_ENGINE.exists():
        needs_build = SRC_ENGINE.stat().st_mtime > BIN_PATH.stat().st_mtime

    if needs_build:
        BIN_PATH.parent.mkdir(parents=True, exist_ok=True)
        cxx = shutil.which("g++") or shutil.which("clang++")
        if not cxx:
            raise EngineError(
                "C++ compiler (g++ / clang++) not found in PATH. "
                "Please compile manually using: g++ -std=c++17 -O2 -Isrc src/engine_b.cpp -o bin/engine_b"
            )
        cmd = [cxx, "-std=c++17", "-Wall", "-Wextra", "-Isrc", str(SRC_ENGINE), "-o", str(BIN_PATH)]
        proc = subprocess.run(cmd, cwd=str(PROJECT_ROOT), capture_output=True, text=True)
        if proc.returncode != 0:
            raise EngineError(f"Failed to compile C++ engine:\n{proc.stderr}")
    return BIN_PATH


def run_command(command: str, *args: Any) -> Dict[str, Any]:
    """Execute one command against the C++ engine and parse its JSON response."""
    binary = ensure_engine_built()
    cmd = [str(binary), command] + [str(a) for a in args]
    proc = subprocess.run(cmd, cwd=str(PROJECT_ROOT), capture_output=True, text=True)
    raw = proc.stdout.strip()
    if not raw:
        raise EngineError(f"Empty response from C++ engine for {command}. stderr: {proc.stderr.strip()}")
    try:
        payload = json.loads(raw)
    except json.JSONDecodeError as exc:
        raise EngineError(f"Invalid JSON from C++ engine: {raw}\n{exc}") from exc

    if not payload.get("ok", False):
        raise EngineError(payload.get("error", f"C++ engine command {command} failed."))
    return payload


# ---------- High-level Member B C++ Engine Wrappers ----------

def ping_engine() -> Dict[str, Any]:
    return run_command("PING")


def get_topics() -> Dict[str, Any]:
    return run_command("GET_TOPICS")


def get_performance(student_id: str) -> Dict[str, Any]:
    return run_command("GET_PERFORMANCE", student_id)


def score_quiz_cpp(answer_key: List[str], user_answers: List[str]) -> Dict[str, Any]:
    return run_command("SCORE_QUIZ", ",".join(answer_key), ",".join(user_answers))


def get_recommendations(student_id: str, limit: int = 5) -> Dict[str, Any]:
    return run_command("GET_RECOMMENDATIONS", student_id, limit)


def inspect_bst(student_id: str, low: float = 0.0, high: float = 100.0) -> Dict[str, Any]:
    return run_command("INSPECT_BST", student_id, low, high)


def inspect_avl_catalogue() -> Dict[str, Any]:
    return run_command("INSPECT_AVL", "--catalogue")


def inspect_avl_rotations(sequence: List[str]) -> Dict[str, Any]:
    return run_command("INSPECT_AVL", ",".join(sequence))


def inspect_heap(student_id: str, extract_count: int = 0) -> Dict[str, Any]:
    return run_command("INSPECT_HEAP", student_id, extract_count)


def inspect_graph(start_node: str = "arrays", target_node: str = "avl_trees") -> Dict[str, Any]:
    return run_command("INSPECT_GRAPH", start_node, target_node)


# ---------- CSV Persistence & Learning Support Loaders ----------

def load_students() -> List[Dict[str, str]]:
    path = DATA_DIR / "students.csv"
    if not path.exists():
        return [{"student_id": "S101", "name": "Ayesha Khan", "email": "ayesha.khan@learnsmart.edu"}]
    with path.open("r", encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f))


def register_student(student_id: str, name: str, email: str) -> bool:
    student_id = student_id.strip()
    name = name.strip()
    email = email.strip()
    if not student_id or not name:
        return False
    students = load_students()
    if any(s["student_id"].lower() == student_id.lower() for s in students):
        return False
    path = DATA_DIR / "students.csv"
    write_header = not path.exists()
    with path.open("a", encoding="utf-8", newline="") as f:
        writer = csv.writer(f)
        if write_header:
            writer.writerow(["student_id", "name", "email"])
        writer.writerow([student_id, name, email or f"{student_id.lower()}@learnsmart.edu"])
    return True


def get_question_csv_path(topic_id: str, difficulty: Optional[str] = None) -> Path:
    """Return the exact CSV file path in `data/` for a topic and difficulty level."""
    prefix_map = {
        "binary_search_trees": "bst",
        "avl_trees": "avl",
        "heaps": "binary_heap",
        "graphs": "graphs",
    }
    diff = (difficulty or "all").strip().lower()
    if topic_id in prefix_map:
        prefix = prefix_map[topic_id]
        if diff in ("easy", "medium", "hard"):
            split_path = DATA_DIR / f"{prefix}_{diff}_questions.csv"
            if split_path.exists():
                return split_path
        topic_path = DATA_DIR / f"{prefix}_questions.csv"
        if topic_path.exists():
            return topic_path
    return DATA_DIR / "questions.csv"


def load_questions(topic_id: Optional[str] = None, difficulty: Optional[str] = None) -> List[Dict[str, str]]:
    """Load 10 questions for Easy/Medium/Hard CSVs, or 15 balanced questions (5 Easy + 5 Medium + 5 Hard) for All."""
    rows: List[Dict[str, str]] = []
    diff = (difficulty or "all").strip().lower()
    if topic_id:
        csv_path = get_question_csv_path(topic_id, diff)
        if csv_path.exists():
            with csv_path.open("r", encoding="utf-8", newline="") as f:
                rows = list(csv.DictReader(f))
            if csv_path.name == "questions.csv":
                rows = [r for r in rows if r.get("topic_id") == topic_id]
    else:
        combined = DATA_DIR / "questions.csv"
        if combined.exists():
            with combined.open("r", encoding="utf-8", newline="") as f:
                rows = list(csv.DictReader(f))

    if diff == "all":
        easy_q = [r for r in rows if r.get("difficulty", "").lower() == "easy"][:5]
        med_q = [r for r in rows if r.get("difficulty", "").lower() == "medium"][:5]
        hard_q = [r for r in rows if r.get("difficulty", "").lower() == "hard"][:5]
        balanced = easy_q + med_q + hard_q
        return balanced if balanced else rows[:15]

    rows = [r for r in rows if r.get("difficulty", "").lower() == diff]
    return rows[:10]


def save_quiz_attempt(student_id: str, topic_id: str, score: int, total_marks: int) -> int:
    """Append a scored quiz attempt to `data/quiz_results.csv` and return new attempt_id."""
    path = DATA_DIR / "quiz_results.csv"
    next_id = 1
    if path.exists():
        with path.open("r", encoding="utf-8", newline="") as f:
            reader = list(csv.DictReader(f))
            if reader:
                ids = [int(r["attempt_id"]) for r in reader if r.get("attempt_id", "").isdigit()]
                next_id = (max(ids) + 1) if ids else 1
    write_header = not path.exists()
    with path.open("a", encoding="utf-8", newline="") as f:
        writer = csv.writer(f)
        if write_header:
            writer.writerow(["attempt_id", "student_id", "topic_id", "score", "total_marks", "date"])
        writer.writerow([next_id, student_id, topic_id, score, total_marks, date.today().isoformat()])
    return next_id


def load_tutor_notes(topic_id: str) -> Optional[Dict[str, str]]:
    path = DATA_DIR / "tutor_notes.csv"
    if not path.exists():
        return None
    with path.open("r", encoding="utf-8", newline="") as f:
        for row in csv.DictReader(f):
            if row.get("topic_id") == topic_id:
                return row
    return None


def load_learning_resources(topic_id: str) -> List[Dict[str, str]]:
    path = DATA_DIR / "learning_resources.csv"
    if not path.exists():
        return []
    with path.open("r", encoding="utf-8", newline="") as f:
        return [row for row in csv.DictReader(f) if row.get("topic_id") == topic_id]


def load_revision_tasks(student_id: str) -> List[Dict[str, str]]:
    path = DATA_DIR / "revision_tasks.csv"
    if not path.exists():
        return []
    with path.open("r", encoding="utf-8", newline="") as f:
        return [r for r in csv.DictReader(f) if r.get("student_id") == student_id]


def add_revision_task(student_id: str, topic_id: str, priority: int = 50) -> bool:
    """Add a topic to `data/revision_tasks.csv` if not already pending."""
    path = DATA_DIR / "revision_tasks.csv"
    existing = []
    next_id = 1
    if path.exists():
        with path.open("r", encoding="utf-8", newline="") as f:
            existing = list(csv.DictReader(f))
            ids = [int(r["task_id"]) for r in existing if r.get("task_id", "").isdigit()]
            next_id = (max(ids) + 1) if ids else 1
    for r in existing:
        if r.get("student_id") == student_id and r.get("topic_id") == topic_id and r.get("status") == "Pending":
            return False
    write_header = not path.exists()
    with path.open("a", encoding="utf-8", newline="") as f:
        writer = csv.writer(f)
        if write_header:
            writer.writerow(["task_id", "student_id", "topic_id", "status", "priority"])
        writer.writerow([next_id, student_id, topic_id, "Pending", priority])
    return True


def complete_next_revision_task(student_id: str) -> Optional[Dict[str, str]]:
    """FIFO dequeue: mark the oldest Pending task for `student_id` as Completed."""
    path = DATA_DIR / "revision_tasks.csv"
    if not path.exists():
        return None
    with path.open("r", encoding="utf-8", newline="") as f:
        rows = list(csv.DictReader(f))
    completed_row = None
    for r in rows:
        if r.get("student_id") == student_id and r.get("status") == "Pending":
            r["status"] = "Completed"
            completed_row = dict(r)
            break
    if completed_row:
        with path.open("w", encoding="utf-8", newline="") as f:
            writer = csv.DictWriter(f, fieldnames=["task_id", "student_id", "topic_id", "status", "priority"])
            writer.writeheader()
            writer.writerows(rows)
    return completed_row


def restore_revision_task(task_id: str) -> bool:
    """Undo helper: revert a Completed task back to Pending."""
    path = DATA_DIR / "revision_tasks.csv"
    if not path.exists():
        return False
    with path.open("r", encoding="utf-8", newline="") as f:
        rows = list(csv.DictReader(f))
    changed = False
    for r in rows:
        if str(r.get("task_id")) == str(task_id):
            r["status"] = "Pending"
            changed = True
            break
    if changed:
        with path.open("w", encoding="utf-8", newline="") as f:
            writer = csv.DictWriter(f, fieldnames=["task_id", "student_id", "topic_id", "status", "priority"])
            writer.writeheader()
            writer.writerows(rows)
    return changed
