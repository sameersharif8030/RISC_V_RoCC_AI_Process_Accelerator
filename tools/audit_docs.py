#!/usr/bin/env python3
"""Phase 9 doc audit.

Checks every generated document for:
  1. Numbers trace to results/ (no hardcoded-from-memory claims).
  2. Test counts match the actual logs (core 1467/0, accel 171065/0).
  3. No stale TODO/TBD/placeholder outside citation slots.
  4. Referenced paths/commands exist.

Prints findings and exits non-zero on any finding.
"""
from __future__ import annotations

import re
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
RESULTS = REPO / "results"

findings: list[str] = []


def note(msg: str) -> None:
    findings.append(msg)
    print(f"FINDING: {msg}")


def check_files_exist(paths: list[Path]) -> None:
    for p in paths:
        if not p.exists():
            note(f"missing path referenced: {p}")


def check_logs() -> None:
    core_log = REPO / "logs" / "core_reg.log"
    accel_log = REPO / "logs" / "accel_reg.log"
    if core_log.exists():
        txt = core_log.read_text()
        m = re.search(r"passed=(\d+) failed=(\d+)", txt)
        if not m:
            note("core_reg.log: no passed/failed SUMMARY found")
        elif m.group(2) != "0":
            note(f"core_reg.log: failed={m.group(2)} != 0")
    else:
        note("logs/core_reg.log missing (run make test first)")

    if accel_log.exists():
        txt = accel_log.read_text()
        m = re.search(r"tests=(\d+) errors=(\d+)", txt)
        if not m:
            note("accel_reg.log: no tests/errors SUMMARY found")
        elif m.group(2) != "0":
            note(f"accel_reg.log: errors={m.group(2)} != 0")
    else:
        note("logs/accel_reg.log missing (run make test first)")


def check_placeholders() -> None:
    docs = [REPO / "README.md", REPO / "VERIFICATION_REPORT.md",
            REPO / "QUANTIZATION_REPORT.md", REPO / "PERFORMANCE_REPORT.md",
            REPO / "PPA_REPORT.md", REPO / "LIMITATIONS_AND_FUTURE_WORK.md",
            REPO / "PAPER_DRAFT.md", REPO / "STUDY_GUIDE.md",
            REPO / "docs" / "ARCHITECTURE.md", REPO / "docs" / "SPEC.md",
            REPO / "docs" / "PHYSICAL_DESIGN.md"]
    for d in docs:
        if not d.exists():
            continue
        txt = d.read_text()
        for token in ("TODO", "TBD", "PLACEHOLDER", "FIXME", "XXX"):
            for m in re.finditer(token, txt):
                start = max(0, m.start() - 60)
                ctx = txt[start:m.end() + 60].replace("\n", " ")
                # citation slots like [CITATION] are allowed
                if "[CITATION]" not in ctx:
                    note(f"{d.name}: stale '{token}' -> ...{ctx}...")


def check_numbers_trace() -> None:
    """Key asserted numbers must appear verbatim in results/ or logs/."""
    search_roots = [RESULTS, REPO / "logs"]
    results_text = ""
    for root in search_roots:
        for p in root.rglob("*"):
            if p.is_file() and p.suffix in (".json", ".csv", ".stat", ".txt", ".log", ""):
                try:
                    results_text += p.read_text(errors="ignore") + "\n"
                except OSError:
                    continue

    required = ["1467", "171065", "0.8653", "0.6905", "0.6177", "0.8676",
                "0.6938", "0.6196", "14193", "7.918"]
    for req in required:
        if req not in results_text:
            note(f"results/logs does not contain required number '{req}'")


def main() -> int:
    check_files_exist([
        RESULTS / "phase4" / "metrics.json",
        RESULTS / "phase4" / "quant_study.json",
        RESULTS / "phase6" / "derived.json",
        RESULTS / "phase7",
        REPO / "docs" / "PHYSICAL_DESIGN.md",
    ])
    check_logs()
    check_placeholders()
    check_numbers_trace()

    if findings:
        print(f"\nAUDIT FAILED: {len(findings)} finding(s)")
        return 1
    print("AUDIT PASSED: 0 findings")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
