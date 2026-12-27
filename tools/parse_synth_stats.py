#!/usr/bin/env python3
"""Parse Yosys synth_full_*.log files into results/phase7/ stat + LTP files.

Asserts: 0 Yosys ERROR lines, 0 latches (no 'latch inferred' line without
'No latch'). Writes one synth_<top>.stat and synth_<top>_ltp.txt per module.
"""
import re
import sys
from pathlib import Path

LOGS = Path("logs")
RESULTS = Path("results/phase7")
RESULTS.mkdir(parents=True, exist_ok=True)

TOPS = ["mac_pe", "mac_array", "post_process", "scratchpad",
        "top_accelerator", "rv32im_core", "top"]

ok = True
for top in TOPS:
    log = LOGS / f"synth_full_{top}.log"
    txt = log.read_text()
    errs = [l for l in txt.splitlines() if l.startswith("ERROR")]
    if errs:
        ok = False
        print(f"SYNTH {top}: Yosys ERRORs -> {errs}", file=sys.stderr)
    # Latch check: any 'latch inferred' line that is not 'No latch inferred'
    latch_lines = [l for l in txt.splitlines()
                   if "latch inferred" in l.lower() and "No latch" not in l]
    if latch_lines:
        ok = False
        print(f"SYNTH {top}: latches -> {latch_lines}", file=sys.stderr)

    # Longest topological path
    m = re.search(r"Longest topological path in " + re.escape(top) +
                  r" \(length=(\d+)\):", txt)
    ltp = m.group(1) if m else "NA"
    (RESULTS / f"synth_{top}_ltp.txt").write_text(ltp)

    # Stat block: between "=== top ===" and the next "N. Executing" pass header
    lines = txt.splitlines()
    start = next((i for i, l in enumerate(lines) if l.strip() == f"=== {top} ==="), None)
    stat = []
    if start is not None:
        for l in lines[start + 1:]:
            if re.match(r"^\d+\.\s+Executing", l.strip()):
                break
            stat.append(l)
    (RESULTS / f"synth_{top}.stat").write_text("\n".join(stat).strip())

    # copy full log too
    import shutil
    shutil.copy2(log, RESULTS / f"synth_full_{top}.log")
    print(f"{top}: LTP={ltp} errors={len(errs)} latch_lines={len(latch_lines)}")

if not ok:
    print("SYNTH VALIDATION FAILED", file=sys.stderr)
    sys.exit(1)
print("parse_synth_stats: all modules 0 errors, 0 latches")
