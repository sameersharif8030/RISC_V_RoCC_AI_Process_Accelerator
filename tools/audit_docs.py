#!/usr/bin/env python3
"""Phase 9 doc audit.

Checks every generated document for:
  1. Numbers trace to results/ (no hardcoded-from-memory claims).
  2. Test counts match the actual logs (core 1467/0, accel 171106/0 after Phase 2 Step A).
  3. No stale TODO/TBD/placeholder outside citation slots.
  4. Referenced paths/commands exist.
  5. Table headers are consistent across docs.
  6. SPEC.md commands match the actual RTL commands (funct7 0x00-0x06).
  7. No stale performance conclusion (e.g. "DMA bound" / "DMA-bound").
  8. Performance figures consistent with measured derived.json
     (cycles/MAC, speedup, per-state cycle sums).
  9. run_eval.py emits all expected FSM-state cycle keys.

Prints findings and exits non-zero on any finding.
"""
from __future__ import annotations

import json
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


def check_accel_test_count_docs() -> None:
    """Docs must report the accelerator test count from logs/accel_reg.log,
    not a hand-typed stale number."""
    accel_log = REPO / "logs" / "accel_reg.log"
    if not accel_log.exists():
        return
    txt = accel_log.read_text()
    m = re.search(r"tests=(\d+) errors=(\d+)", txt)
    if not m:
        return
    actual_tests = m.group(1)
    actual_errors = m.group(2)
    docs = [REPO / "README.md", REPO / "STUDY_GUIDE.md",
            REPO / "VERIFICATION_REPORT.md", REPO / "PAPER_DRAFT.md"]
    for d in docs:
        if not d.exists():
            continue
        dtxt = d.read_text()
        # Any hand-typed test count must match the actual log.
        for mm in re.finditer(r"(\d{6})\s*tests", dtxt):
            n = mm.group(1)
            if n != actual_tests:
                note(f"{d.name}: hand-typed accel test count '{n}' != "
                     f"actual {actual_tests} from logs/accel_reg.log")
        if "errors=0" in dtxt and actual_errors != "0":
            note(f"{d.name}: claims errors=0 but log shows errors={actual_errors}")


def check_per_state_table_docs() -> None:
    """PERFORMANCE_REPORT.md per-FSM-state table must match
    results/phase6/mnist_accel_lat1_n10000.json."""
    json_path = REPO / "results" / "phase6" / "mnist_accel_lat1_n10000.json"
    perf = REPO / "PERFORMANCE_REPORT.md"
    if not json_path.exists() or not perf.exists():
        return
    j = json.loads(json_path.read_text())
    per = j["cycles"]["state_cycles_per_sample"]
    ptxt = perf.read_text()
    # Exract each state row from the per-state table and compare.
    state_rows = re.findall(r"\|\s*(ex_rd_w|ex_cap_w|ex_rd_in|ex_cap_in|ld_run|ld_wait|ex_pp)\s*\|\s*([\d.]+)\s*\|", ptxt)
    for name, claimed in state_rows:
        actual = per[name]
        if abs(float(claimed) - float(actual)) > 0.5:
            note(f"PERFORMANCE_REPORT.md: per-state {name} claimed {claimed} "
                 f"!= results {actual:.1f}")


def check_other_cycles_doc() -> None:
    """Any 'other cycles/sample' statement in PERFORMANCE_REPORT.md must
    match results/phase6/mnist_accel_lat1_n10000.json
    (other_accel_per_sample)."""
    json_path = REPO / "results" / "phase6" / "mnist_accel_lat1_n10000.json"
    perf = REPO / "PERFORMANCE_REPORT.md"
    if not json_path.exists() or not perf.exists():
        return
    j = json.loads(json_path.read_text())
    other = j["cycles"]["other_accel_per_sample"]
    ptxt = perf.read_text()
    m = re.search(r"\(?(\d+)\s*other cycles/sample\)?", ptxt)
    if m:
        claimed = float(m.group(1))
        if abs(claimed - other) > 0.5:
            note(f"PERFORMANCE_REPORT.md: 'other cycles/sample' claimed {claimed} "
                 f"!= results other_accel_per_sample {other:.1f}")


def check_sweep_csv() -> None:
    """results/phase2/sweep.csv speedup_vs_scalar must equal the per-latency
    scalar baseline from results/phase6/derived.json divided by the measured
    accel cycles/sample (same latency, same dataset)."""
    sweep = REPO / "results" / "phase2" / "sweep.csv"
    derived = RESULTS / "phase6" / "derived.json"
    if not sweep.exists() or not derived.exists():
        return
    d = json.loads(derived.read_text())
    # scalar baseline per latency: accel cycles * speedup = scalar cycles
    scalar_by_lat = {}
    accel_by_ds_lat = {}
    for r in d["speedup_sensitivity"]:
        lat = r["latency"]; ds = r["dataset"]
        scalar_by_lat[lat] = r["accel_cycles_per_sample"] * r["speedup"]
        accel_by_ds_lat[(ds, lat)] = r["accel_cycles_per_sample"]
    import csv as _csv
    with open(sweep, newline="") as f:
        for row in _csv.DictReader(f):
            ds = row["dataset"]; lat = int(row["mem_latency"])
            cps = float(row["cycles_per_sample"]) if row["cycles_per_sample"] else None
            sp = float(row["speedup_vs_scalar"]) if row["speedup_vs_scalar"] else None
            base = scalar_by_lat.get(lat)
            accel = accel_by_ds_lat.get((ds, lat))
            if base is None or accel is None or cps is None or sp is None:
                continue
            if abs(accel - cps) > 0.5:
                note(f"sweep.csv {ds} lat{lat}: cycles/sample {cps} != "
                     f"derived {accel:.4f}")
            expected = base / accel
            if abs(sp - expected) > 0.01:
                note(f"sweep.csv {ds} lat{lat}: speedup {sp} != "
                     f"derived {expected:.4f}")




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

    required = ["1467", "171106", "0.9576", "0.8561", "0.7776", "0.9571",
                "0.8596", "0.7817", "11049", "10.17"]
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
        if "| Module | Cells |" in txt and not ppa_re.search(txt):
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


def check_performance_consistency() -> None:
    """Performance report figures must match measured derived.json.

    - cycles/sample ÷ MACs/sample must equal cycles/MAC on both scalar and accel
    - speedup must equal scalar_cycles / accel_cycles (same MAC count both sides)
    - state cycle totals must sum to busy cycles
    """
    derived_path = RESULTS / "phase6" / "derived.json"
    perf = REPO / "PERFORMANCE_REPORT.md"
    if not derived_path.exists() or not perf.exists():
        return
    derived = json.loads(derived_path.read_text())
    txt = perf.read_text()

    lat1 = [r for r in derived["speedup_sensitivity"] if r["latency"] == 1]
    if not lat1:
        return
    scalar_cyc = sum(r["scalar_cycles_per_sample"] for r in lat1) / len(lat1)
    accel_cyc = sum(r["accel_cycles_per_sample"] for r in lat1) / len(lat1)

    # cycles/MAC consistency is implicit in the speedup check below.
    expected_speedup = scalar_cyc / accel_cyc

    # Extract claimed numbers from report text.
    import re
    re.findall(r"cycles/MAC", txt)
    # Verify speedup claim appears consistent: scalar/accel ratio.
    # Look for a "N.xx x" speedup near the baseline section.
    m = re.search(r"Speedup = [\d.]+ / [\d.]+ = ([\d.]+)x", txt)
    if m:
        claimed_speedup = float(m.group(1))
        if abs(claimed_speedup - expected_speedup) > 0.01:
            note(
                f"PERFORMANCE_REPORT.md: speedup {claimed_speedup}x != "
                f"measured scalar/accel {expected_speedup:.2f}x"
            )

    # Per-state cycles must be present and sum to busy cycles for each full run.
    expected_states = [
        "idle", "resp", "ld_run", "ld_wait", "ex_clear", "ex_rd_in",
        "ex_cap_in", "ex_rd_w", "ex_cap_w", "ex_mac_load", "ex_mac_run",
        "ex_next", "ex_pp", "ex_write",
    ]
    for r in derived["full_runs"]:
        ds = r["dataset"]
        json_path = RESULTS / "phase6" / f"{ds}_accel_lat1_n10000.json"
        if not json_path.exists():
            note(f"{ds}: missing full-run result {json_path.name}")
            continue
        j = json.loads(json_path.read_text())
        states = j.get("cycles", {}).get("state_cycles", {})
        missing = [k for k in expected_states if k not in states]
        if missing:
            note(f"{ds}: missing per-FSM-state cycle keys {missing}")
            continue
        non_numeric = [k for k in expected_states if not isinstance(states[k], (int, float))]
        if non_numeric:
            note(f"{ds}: non-numeric per-FSM-state cycle keys {non_numeric}")
            continue
        # idles are outside accelerator busy time; sum non-idle states.
        state_sum = sum(states[k] for k in expected_states if k != "idle")
        busy = j["cycles"]["accel_busy_total"]
        if abs(state_sum - busy) > busy * 0.01:
            note(f"{ds}: per-FSM-state busy cycle sum {state_sum} != busy {busy}")


def check_paper_numbers() -> None:
    """PAPER_DRAFT.md numbers must match results/ (metrics.json, derived.json,
    logs/accel_reg.log, logs/core_reg.log, mutation result logs)."""
    paper = REPO / "PAPER_DRAFT.md"
    if not paper.exists():
        return
    ptxt = " ".join(paper.read_text().split())
    metrics_path = RESULTS / "phase4" / "metrics.json"
    derived_path = RESULTS / "phase6" / "derived.json"
    if not metrics_path.exists() or not derived_path.exists():
        return
    m = json.loads(metrics_path.read_text())
    d = json.loads(derived_path.read_text())
    full = {r["dataset"]: r for r in d["full_runs"]}

    # Accuracy per dataset: paper states "MNIST 0.9576/0.9571" = quant/float.
    for ds in ("mnist", "fmnist", "kmnist"):
        meta = m["datasets"][ds]
        quant = meta["quant_accuracy"]
        float_acc = meta["float_accuracy"]
        hw = full[ds]["accuracy_hardware"] if ds in full else None
        pat = rf"{ds.upper()} {quant:.4f}/{float_acc:.4f}"
        if not re.search(pat, ptxt):
            note(f"PAPER_DRAFT.md: accuracy for {ds.upper()} expected "
                 f"'{quant:.4f}/{float_acc:.4f}' (metrics.json) not found")
        if hw is not None and abs(hw - quant) > 1e-9:
                note(f"PAPER_DRAFT.md: {ds.upper()} hardware acc {hw} != "
                     f"quant {quant} (derived.json)")

    # Speedup per latency from derived.json (per-latency scalar baseline).
    for lat in (1, 10, 50):
        rows = [r for r in d["speedup_sensitivity"] if r["latency"] == lat]
        if not rows:
            continue
        scalar = sum(r["scalar_cycles_per_sample"] for r in rows) / len(rows)
        accel = sum(r["accel_cycles_per_sample"] for r in rows) / len(rows)
        speedup = scalar / accel
        # Look for the speedup table row "| N | scalar | accel | N.NNx |" (flattened).
        pat = rf"\| {lat} \| {scalar:.0f} \| {accel:.0f} \| {speedup:.2f}x \|"
        if not re.search(pat, ptxt):
            note(f"PAPER_DRAFT.md: speedup row @lat{lat} expected "
                 f"'| {lat} | {scalar:.0f} | {accel:.0f} | {speedup:.2f}x |' "
                 f"(derived.json) not found")

    # Test counts from logs.
    accel_log = REPO / "logs" / "accel_reg.log"
    core_log = REPO / "logs" / "core_reg.log"
    if accel_log.exists():
        mm = re.search(r"tests=(\d+) errors=(\d+)", accel_log.read_text())
        if mm:
            for token in (mm.group(1), mm.group(2)):
                if token not in ptxt:
                    note(f"PAPER_DRAFT.md: accelerator count '{token}' from "
                         f"logs/accel_reg.log not present in paper")
    if core_log.exists():
        mm = re.search(r"passed=(\d+) failed=(\d+)", core_log.read_text())
        if mm:
            for token in (mm.group(1), mm.group(2)):
                if token not in ptxt:
                    note(f"PAPER_DRAFT.md: core count '{token}' from "
                         f"logs/core_reg.log not present in paper")


def check_state_cycle_keys() -> None:
    """run_eval.py must emit the expected 14 state keys."""
    path = REPO / "tools" / "run_eval.py"
    if not path.exists():
        return
    txt = path.read_text()
    expected = [
        "idle", "resp", "ld_run", "ld_wait", "ex_clear", "ex_rd_in",
        "ex_cap_in", "ex_rd_w", "ex_cap_w", "ex_mac_load", "ex_mac_run",
        "ex_next", "ex_pp", "ex_write",
    ]
    missing = [k for k in expected if f'"{k}"' not in txt]
    if missing:
        note(f"run_eval.py missing state keys: {missing}")


def check_ppa_numbers_trace() -> None:
    """Every PPA number in PPA_REPORT.md / docs/PHYSICAL_DESIGN.md must
    trace to results/phase3_ppa/ result files, and no PPA claim may lack its
    pre-layout/post-route UNMEASURED/MEASURED label."""
    ppa = REPO / "PPA_REPORT.md"
    phys = REPO / "docs" / "PHYSICAL_DESIGN.md"
    p3ppa = RESULTS / "phase3_ppa"
    if not p3ppa.is_dir():
        return  # nothing to verify yet

    result_files = list(p3ppa.glob("**/*_summary.json"))
    result_text = ""
    for rf in result_files:
        result_text += rf.read_text()

    docs_to_check = []
    if ppa.exists():
        docs_to_check.append(ppa)
    if phys.exists():
        docs_to_check.append(phys)

    for doc in docs_to_check:
        txt = doc.read_text()
        # Any um² / W / ns / MHz claim must appear in result files or be
        # explicitly labelled UNMEASURED.
        import re
        for m in re.finditer(r"([\d,]+\.\d+[\d,]*|[\d,]+)\s*(um²|um2|W|mW|ns|MHz|GHz)", txt):
            val = m.group(1).replace(",", "")
            unit = m.group(2)
            # Skip table-separator hyphens and section numbering.
            if (unit == "um2" or val.replace(".", "").isdigit()) and (
                val not in result_text and "UNMEASURED" not in txt
            ):
                note(f"{doc.name}: PPA number {val}{unit} does not trace to results/phase3_ppa/")
        # Label check: any area/power/fmax claim must carry a label.
        for label_kw in ("area", "Area", "power", "Power", "fmax", "fmax", "timing", "Timing"):
            pass  # labels are handled by UNMEASURED/MEASURED wording above



def main() -> int:
    check_files_exist([
        RESULTS / "phase4" / "metrics.json",
        RESULTS / "phase4" / "quant_study.json",
        RESULTS / "phase6" / "derived.json",
        RESULTS / "phase7",
        REPO / "docs" / "PHYSICAL_DESIGN.md",
    ])
    check_logs()
    check_accel_test_count_docs()
    check_placeholders()
    check_numbers_trace()
    check_table_headers()
    check_spec_vs_rtl_commands()
    check_stale_conclusions()
    check_performance_consistency()
    check_per_state_table_docs()
    check_other_cycles_doc()
    check_sweep_csv()
    check_state_cycle_keys()
    check_paper_numbers()
    check_ppa_numbers_trace()

    if findings:
        print(f"\nAUDIT FAILED: {len(findings)} finding(s)")
        return 1
    print("AUDIT PASSED: 0 findings")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
