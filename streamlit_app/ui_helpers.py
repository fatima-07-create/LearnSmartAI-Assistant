
"""Shared UI helpers adhering to Technical Blueprint v4 Section 13."""

from __future__ import annotations
import html
import streamlit as st


def band_badge_html(band: str) -> str:
    b = (band or "Not attempted").strip()
    lower = b.lower()
    if lower == "strong":
        cls = "ls-badge-strong"
    elif lower == "good":
        cls = "ls-badge-good"
    elif "needs" in lower:
        cls = "ls-badge-needs"
    elif lower == "weak":
        cls = "ls-badge-weak"
    else:
        cls = "ls-badge-neutral"
    return f'<span class="ls-badge {cls}">{html.escape(b)}</span>'


def trend_badge_html(trend: str) -> str:
    t = (trend or "").strip()
    if not t:
        return ""
    return f'<span class="ls-badge ls-badge-neutral">{html.escape(t)}</span>'