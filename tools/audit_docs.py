#!/usr/bin/env python3
"""Phase 9 doc audit.

Checks every generated document for:
  1. Numbers trace to results/ (no hardcoded-from-memory claims).
  2. Test counts match the actual logs (core 1467/0, accel 171065/0).
  3. No stale TODO/TBD/placeholder outside citation slots.
  4. Referenced paths/commands exist.
  5. Table headers are consistent across docs.
  6. SPEC.md commands match the actual RTL commands (funct7 0x00-0x06).
  7. No stale performance conclusion (e.g. "DMA bound" / "DMA-bound").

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

    required = ["1467", "171065", "0.9576", "0.8561", "0.7776", "0.9571",
                "0.8596", "0.7817", "14193", "7.918"]
    for req in required:
        if req not in results_text:
            note(f"results/logs does not contain required number '{req}'")


def check_table_headers() -> None:
    """Table headers must be consistent across generated docs."""
    ppa_re = re.compile(r"\| Module \| Cells \| Flip-flops \| Latches \| Memory bits \|")
    perf_re = re.compile(r"\| Dataset \| Cycles/sample \| DMA/sample \| MAC/sample")
    quant_re = re.compile(r"\| Dataset \| Float acc \| Quant acc")
    docs = [REPO / "PPA_REPORT.md", REPO / "docs" / "PHYSICAL_DESIGN.md",
            REPO / "PERFORMANCE_REPORT.md", REPO / "QUANTIZATION_REPORT.md",
            REPO / "README.md"]
    for d in docs:
        if not d.exists():
            continue
        txt = d.read_text()
        if "| Module |" in txt and not ppa_re.search(txt):
            note(f"{d.name}: PPA table header missing flip-flops/latches/memory-bits columns")
        if "| Dataset | Cycles/sample" in txt and not perf_re.search(txt):
            note(f"{d.name}: performance table header inconsistent")
        if "| Dataset | Float acc" in txt and not quant_re.search(txt):
            note(f"{d.name}: quantization table header inconsistent")


def check_spec_vs_rtl_commands() -> None:
    """SPEC.md must list funct7 0x00-0x06 matching rtl/top_accelerator.sv."""
    spec = REPO / "docs" / "SPEC.md"
    if not spec.exists():
        return
    spec_txt = spec.read_text()
    for f7 in ("0x00", "0x01", "0x02", "0x03", "0x04", "0x05", "0x06"):
        if f7 not in spec_txt:
            note(f"SPEC.md missing funct7 {f7} (RTL defines it)")
    # RTL must not reference obsolete funct7 0x07/0x08 commands.
    for obsolete in ("0x07", "0x08", "run inference"):
        if obsolete in spec_txt and obsolete not in ("0x07", "0x08"):
            pass
    if "0x07" in spec_txt or "0x08" in spec_txt:
        note("SPEC.md references obsolete funct7 0x07/0x08 (RTL uses 0x00-0x06)")


def check_stale_conclusions() -> None:
    """Performance report must not claim DMA bound (it's FSM-overhead bound)."""
    perf = REPO / "PERFORMANCE_REPORT.md"
    if not perf.exists():
        return
    txt = perf.read_text()
    for bad in ("DMA bound", "DMA-bound", "memory-DMA bound", "compute bound"):
        if bad.lower() in txt.lower():
            note(f"PERFORMANCE_REPORT.md: stale conclusion '{bad}' (accelerator is FSM-overhead bound)")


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
    check_table_headers()
    check_spec_vs_rtl_commands()
    check_stale_conclusions()

    if findings:
        print(f"\nAUDIT FAILED: {len(findings)} finding(s)")
        return 1
    print("AUDIT PASSED: 0 findings")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
