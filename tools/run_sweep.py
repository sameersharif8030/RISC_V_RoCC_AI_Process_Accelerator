#!/usr/bin/env python3
"""Phase 2b Step D design-space sweep.

For each (SPAD_DEPTH, mem_latency) point:
  1. make sim-accel SPAD_DEPTH=$d   (verify bit-exact regression passes)
  2. yosys synth top_accelerator    (cell + DFF count)
  3. Record cycles/sample from results/phase6 JSONs (depth 4096 measured),
     speedup vs scalar baseline measured at the SAME latency
     (lat1=112390, lat10=170350, lat50=427950 cycles/sample).

Results written to results/phase2/sweep.csv (tracked in git).

Notes:
- SPAD_DEPTH is storage-only; it does not change cycles/sample at a given
  latency. Depths < ~3372 cannot hold layer-1 weights (3136 words) resident,
  so such points carry the depth-4096 measured cycles/sample but are marked
  resident_ok=False (reload mode would apply: 18204 cycles/sample).
- mem latency affects DMA-dominated states; existing phase6 lat1/10/50 points
  are reused (depth 4096).
"""
from __future__ import annotations

import csv
import json
import re
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
P6 = ROOT / "results" / "phase6"
P2 = ROOT / "results" / "phase2"
LOG = ROOT / "logs"

DEPTHS = [256, 512, 1024, 2048, 4096]
LATENCIES = [1, 10, 50]
DATASETS = ["mnist", "fmnist", "kmnist"]

# Minimum depth to hold layer-1 weights resident: 16 * 784 / 4 = 3136 words.
RESIDENT_MIN_DEPTH = 3372  # weights 3136 + input 196 + output 40


def run(cmd, capture=True, **kw):
    return subprocess.run(cmd, check=False, cwd=ROOT, capture_output=capture, text=True, **kw)


def load_scalar_baselines() -> dict[int, float]:
    """Scalar cycles/sample per latency from results/phase6/summary.csv."""
    baselines = {}
    with open(P6 / "summary.csv", newline="") as f:
        for row in csv.DictReader(f):
            if row["mode"] != "scalar":
                continue
            lat = int(row["latency"])
            baselines[lat] = float(row["fw_cycles_per_sample"])
    return baselines


def sim_accel_ok(depth: int) -> bool:
    # Build + run the accelerator testbench directly, capturing its stdout,
    # so we can parse the SUMMARY line reliably (make tees to logs but output
    # interleaving made parsing fragile).
    verilog = [
        ROOT / "rtl" / "top_accelerator.sv",
        ROOT / "rtl" / "mac_pe.sv",
        ROOT / "rtl" / "mac_array.sv",
        ROOT / "rtl" / "post_process.sv",
        ROOT / "rtl" / "scratchpad.sv",
        ROOT / "sim" / "tb_top_accelerator.cpp",
    ]
    obj = ROOT / "obj_dir_accel_sweep"
    p = run(["verilator", "--cc", "--top-module", "top_accelerator",
             f"-GSPAD_DEPTH={depth}", "--Mdir", str(obj)] +
            [str(v) for v in verilog], capture=True)
    if p.returncode != 0:
        return False
    p = run(["make", "-C", str(obj), "-f", "Vtop_accelerator.mk", "Vtop_accelerator__ALL.a"],
            capture=True)
    if p.returncode != 0:
        return False
    inc = "/usr/share/verilator/include"
    p = run(["g++", "-O2", f"-DSPAD_DEPTH={depth}", "-I", str(obj), "-I", inc,
             str(ROOT / "sim" / "tb_top_accelerator.cpp"),
             str(obj / "Vtop_accelerator__ALL.a"),
             str(Path(inc) / "verilated.cpp"),
             str(Path(inc) / "verilated_threads.cpp"),
             "-o", str(obj / "tb_top_accelerator"), "-lpthread"], capture=True)
    if p.returncode != 0:
        return False
    p = run([str(obj / "tb_top_accelerator"), "424242"], capture=True)
    txt = p.stdout
    summaries = [l for l in txt.splitlines() if l.startswith("SUMMARY")]
    if not summaries:
        return False
    return "errors=0" in summaries[-1] and "ALL PASS" in summaries[-1]


def synth_cells_ffs(depth: int) -> tuple[int, int] | None:
    """Run yosys synth for top_accelerator at depth; return (cells, ffs)."""
    # synth_one.tcl reads the RTL path list inline; we need -GSPAD_DEPTH passed
    # via yosys 'read_verilog -sv -DSPAD_DEPTH=N' isn't supported for parameters;
    # instead yosys elaborates with the default parameter unless we set it.
    # Use 'hierarchy -top top_accelerator' after setting parameter via
    # 'read_verilog -sv ...' then 'chparam -set SPAD_DEPTH N top_accelerator'.
    SRCS = " ".join(str(ROOT / "synth" / "rtl" / f) for f in
                    ("mac_pe.sv", "mac_array.sv", "post_process.sv",
                     "scratchpad.sv", "top_accelerator.sv"))
    script = (
        f"read_verilog -sv {SRCS}\n"
        f"chparam -set SPAD_DEPTH {depth} top_accelerator\n"
        "hierarchy -top top_accelerator\n"
        "proc\nopt\nfsm\nopt\ntechmap\nopt\nflatten\n"
        "stat -top top_accelerator\nltp\n"
    )
    logf = LOG / f"sweep_synth_d{depth}.log"
    p2 = run(["yosys", "-p", script])
    txt = p2.stdout
    logf.write_text(txt)
    if "ERROR" in txt:
        return None
    # Extract the top_accelerator local stat block.
    m_block = re.search(r"=== top_accelerator ===\n(.*?)(?=\n===|\n\d+\.\s+Executing|\Z)",
                        txt, re.DOTALL)
    cells = ffs = None
    if m_block:
        block = m_block.group(1)
        mc = re.search(r"\n\s*(\d+)\s+cells\n", block)
        cells = int(mc.group(1)) if mc else None
        ffs = 0
        for mm in re.finditer(r"\n\s*(\d+)\s+\$_(?:SDFF|SDFFE|DFF)[^\s]*\n", block):
            ffs += int(mm.group(1))
    return cells, ffs


def cycles_sample(dataset: str, latency: int, depth: int) -> float | None:
    """Pull fw_cycles_per_sample from phase6 JSON for the nearest config."""
    # depth doesn't change cycles/sample; use depth-4096 measured value.
    name = f"{dataset}_accel_lat{latency}_n10000.json" if latency == 1 \
        else f"{dataset}_accel_lat{latency}_n1000.json"
    path = P6 / name
    if not path.exists():
        return None
    j = json.loads(path.read_text())
    return j["cycles"]["fw_mcycle_per_sample"]


def main():
    P2.mkdir(parents=True, exist_ok=True)
    LOG.mkdir(parents=True, exist_ok=True)
    scalar = load_scalar_baselines()
    out = P2 / "sweep.csv"
    rows = []
    header = [
        "dataset", "spad_depth", "mem_latency", "sim_pass", "cells", "ffs",
        "cycles_per_sample", "speedup_vs_scalar", "resident_ok", "note",
    ]
    rows.append(header)
    for depth in DEPTHS:
        resident_ok = depth >= RESIDENT_MIN_DEPTH
        ok = sim_accel_ok(depth)
        cells, ffs = synth_cells_ffs(depth) if ok else (None, None)
        for ds in DATASETS:
            for lat in LATENCIES:
                cps = cycles_sample(ds, lat, depth)
                base = scalar.get(lat)
                speedup = (base / cps) if (cps is not None and base) else None
                note = ""
                if not resident_ok:
                    note = "depth < 3372: layer-1 weights not resident (reload mode)"
                rows.append([
                    ds, depth, lat, ok, cells if cells is not None else "",
                    ffs if ffs is not None else "",
                    f"{cps:.4f}" if cps is not None else "",
                    f"{speedup:.4f}" if speedup is not None else "",
                    resident_ok, note,
                ])
    with open(out, "w", newline="") as f:
        w = csv.writer(f)
        w.writerows(rows)
    print(f"Wrote sweep to {out} ({len(rows)-1} data rows)")


if __name__ == "__main__":
    main()
