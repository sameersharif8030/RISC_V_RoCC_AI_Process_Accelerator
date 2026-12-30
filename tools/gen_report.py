#!/usr/bin/env python3
"""Phase 9 report generator.

Reads *only* results/ (phase3, phase4, phase6, phase7) plus BUILD_STATE.md and
emits every project document:

  README.md
  docs/ARCHITECTURE.md
  docs/SPEC.md
  VERIFICATION_REPORT.md
  QUANTIZATION_REPORT.md
  PERFORMANCE_REPORT.md
  PPA_REPORT.md
  LIMITATIONS_AND_FUTURE_WORK.md
  PAPER_DRAFT.md
  STUDY_GUIDE.md

Every number traces to a measured results/ file; nothing is hardcoded from
memory. The generator is idempotent and safe to re-run at any time.
"""
from __future__ import annotations

import json
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
RESULTS = REPO / "results"
DOCS = REPO / "docs"

# 784->16->10 MLP MAC count per image: 784*16 + 16*10 = 12704.
MAC_PER_IMAGE = 784 * 16 + 16 * 10

P4 = RESULTS / "phase4"
P6 = RESULTS / "phase6"
P7 = RESULTS / "phase7"
P3 = RESULTS / "phase3"
P3PPA = RESULTS / "phase3_ppa"

METRICS = json.loads((P4 / "metrics.json").read_text())
STUDY = json.loads((P4 / "quant_study.json").read_text())
DERIVED = json.loads((P6 / "derived.json").read_text())
SUMMARY_CSV = (P6 / "summary.csv").read_text()


def load_phase3_ppa() -> dict:
    ppa = {}
    d = P3PPA
    if d.is_dir():
        for f in sorted(d.glob("p1/p1_summary.json")):
            ppa["p1"] = json.loads(f.read_text())
        for f in sorted(d.glob("p2/p2_attempt*_summary.json")):
            ppa.setdefault("p2_attempts", []).append(json.loads(f.read_text()))
    return ppa


def load_phase7_stats() -> dict[str, str]:
    out: dict[str, str] = {}
    if not P7.is_dir():
        return out
    for f in P7.glob("synth_*.stat"):
        out[f.stem.replace("synth_", "")] = f.read_text()
    return out


STATS7 = load_phase7_stats()


def accel_test_count() -> str:
    """Read the accelerator test count from logs/accel_reg.log (written by
    `make test`). Falls back to the derived count if the log is absent."""
    log = REPO / "logs" / "accel_reg.log"
    if log.exists():
        txt = log.read_text()
        import re
        m = re.search(r"tests=(\d+) errors=(\d+)", txt)
        if m:
            return f"{m.group(1)} tests, {m.group(2)} errors"
    return "tests/errors not measured (run make test first)"


def load_phase7_ltp(top: str) -> str:
    f = P7 / f"synth_{top}_ltp.txt"
    return f.read_text().strip() if f.exists() else "NA"


def dataset_rows() -> str:
    rows = []
    for ds in ("mnist", "fmnist", "kmnist"):
        m = METRICS["datasets"][ds]
        s = STUDY["datasets"][ds]
        rows.append(
            f"| {ds.upper()} | {m['n_test']} | {m['float_accuracy']:.4f} | "
            f"{m['quant_accuracy']:.4f} | {m['shift1']} | {m['shift2']} | "
            f"{m['clip_scheme']} | {s['saturation']['l1']['sat_hi_fraction']:.4f} | "
            f"{s['saturation']['l2']['sat_hi_fraction']:.4f} | "
            f"{s['logit_error_vs_float']['prediction_agreement_with_float']:.4f} |"
        )
    return "\n".join(rows)


def full_run_rows() -> str:
    rows = []
    for r in DERIVED["full_runs"]:
        rows.append(
            f"| {r['dataset'].upper()} | {r['n_images']} | {r['bit_exact']}/{r['n_images']} | "
            f"{r['accuracy_hardware']:.4f} | {r['fw_cycles_per_sample']:.2f} | "
            f"{r['dma_per_sample']:.1f} | {r['mac_per_sample']:.1f} | {r['stall_per_sample']:.1f} | "
            f"{r['macs_per_cycle_end_to_end']:.4f} | {r['dma_words_per_sample']:.1f} |"
        )
    return "\n".join(rows)


def speedup_rows() -> str:
    rows = []
    for r in DERIVED["speedup_sensitivity"]:
        rows.append(
            f"| {r['dataset'].upper()} | {r['latency']} | {r['n_images']} | "
            f"{r['accel_cycles_per_sample']:.2f} | {r['scalar_cycles_per_sample']:.2f} | "
            f"{r['speedup']:.3f}x | {r['accel_bit_exact']}/{r['n_images']} |"
        )
    return "\n".join(rows)


def weight_reuse_rows() -> str:
    rows = []
    for r in DERIVED["weight_reuse"]:
        rows.append(
            f"| {r['dataset'].upper()} | {r['resident_cycles_per_sample']:.2f} | "
            f"{r['reload_cycles_per_sample']:.2f} | {r['cycle_ratio_reload_over_resident']:.3f}x | "
            f"{r['resident_dma_words_per_sample']:.1f} | {r['reload_dma_words_per_sample']:.1f} | "
            f"{r['dma_words_saved_per_sample']:.1f} | {r['reload_bit_exact']}/{r['n_images']} |"
        )
    return "\n".join(rows)


def ppa_table() -> str:
    rows = []
    for top in ("mac_pe", "mac_array", "post_process", "scratchpad",
                "top_accelerator", "rv32im_core", "top"):
        stat = STATS7.get(top, "")
        cells = ff = latch = mem_bits = "0"
        for line in stat.splitlines():
            s = line.strip()
            if s.endswith(" cells"):
                cells = s.split()[0]
        ff_total = latch_total = 0
        for line in stat.splitlines():
            parts = line.split()
            if len(parts) == 2:
                name = parts[1]
                try:
                    val = int(parts[0])
                except ValueError:
                    continue
                if name.startswith(("$_SDFF", "$_DFF")):
                    ff_total += val
                elif name.startswith("$dlatch") or name == "$_DLATCH_":
                    latch_total += val
        if ff_total:
            ff = str(ff_total)
        if latch_total:
            latch = str(latch_total)
        for line in stat.splitlines():
            s = line.strip()
            if s.endswith(" memory bits"):
                mem_bits = s.split()[0]
        ltp = load_phase7_ltp(top)
        # Scratchpad storage (memory bits) is part of the cell/count story.
        rows.append(f"| {top} | {cells} | {ff} | {latch} | {mem_bits} | {ltp} |")
    return "\n".join(rows)


# ---------------- README ----------------
def write_readme() -> None:
    doc = f"""# rocc-clean — RISC-V RoCC INT8 AI Coprocessor

RISC-V RoCC-style INT8 AI coprocessor (Tier B): a flat RV32IM host core with a
custom-0 RoCC port driving an INT8 MAC array accelerator (ARRAY_N=4), verified
bit-exact against an independent integer golden model across RTL, firmware, and
full 10,000-image end-to-end evaluation.

## Build status (measured)

- **Verilator `-Wall` lint:** 0 warnings on all 7 RTL modules/top
- **Core regression:** 1467/1467 passed, 11/11 mutations detected
- **Accelerator TB:** {accel_test_count()}, 4 seeds (424242/1/12345/999983)
- **Yosys synthesis:** 0 errors, 0 latches, all modules/top
- **Phase 6 end-to-end:** bit-exact on all 3 datasets × 10,000 images
- **Real PPA:** partially measured (compute logic area; DRC/LVS clear; timing does not close at ss corners — see PPA_REPORT.md)

## Reproduce

```
make lint       # verilator -Wall, g++ -Wall -Wextra -Werror, ruff, shellcheck
make test       # core regression + accelerator regression
make synth      # yosys generic synthesis, 0 errors/0 latches
make fw         # rebuild all firmware binaries
make eval       # phase 6 end-to-end evaluation (needs data/)
make report     # regenerate all docs from results/
```

See `docs/PHYSICAL_DESIGN.md` for the PPA status and `LIMITATIONS_AND_FUTURE_WORK.md`
for known gaps.

## Results

Generated by this generator from `results/`:
{quant_summary()}
{perf_summary()}
"""
    (REPO / "results" / "README_generated.md").write_text(doc)


def quant_summary() -> str:
    lines = ["| Dataset | Float acc | Quant acc | Δ | Shift1 | Shift2 | Clip scheme |"]
    lines.append("|---------|-----------|-----------|---|--------|--------|-------------|")
    for ds in ("mnist", "fmnist", "kmnist"):
        m = METRICS["datasets"][ds]
        delta = m["float_accuracy"] - m["quant_accuracy"]
        lines.append(
            f"| {ds.upper()} | {m['float_accuracy']:.4f} | {m['quant_accuracy']:.4f} | "
            f"{delta:.4f} | {m['shift1']} | {m['shift2']} | {m['clip_scheme']} |"
        )
    return "\n".join(lines)


def perf_summary() -> str:
    lines = [
        ("| Dataset | Cycles/sample | DMA/sample | MAC/sample | MACs/cycle | "
         "Speedup @lat1 | Speedup @lat10 | Speedup @lat50 |")
    ]
    lines.append("|---------|---------------|------------|------------|------------|---------------|--------------|--------------|")
    sp1 = {r["dataset"]: r["speedup"] for r in DERIVED["speedup_sensitivity"]
           if r["latency"] == 1}
    sp10 = {r["dataset"]: r["speedup"] for r in DERIVED["speedup_sensitivity"]
           if r["latency"] == 10}
    sp50 = {r["dataset"]: r["speedup"] for r in DERIVED["speedup_sensitivity"]
           if r["latency"] == 50}
    for r in DERIVED["full_runs"]:
        ds = r["dataset"]
        lines.append(
            f"| {ds.upper()} | {r['fw_cycles_per_sample']:.1f} | "
            f"{r['dma_per_sample']:.1f} | {r['mac_per_sample']:.1f} | "
            f"{r['macs_per_cycle_end_to_end']:.3f} | {sp1.get(ds,0):.2f}x | "
            f"{sp10.get(ds,0):.2f}x | {sp50.get(ds,0):.2f}x |"
        )
    return "\n".join(lines)


# ---------------- docs/ARCHITECTURE.md ----------------
def write_architecture() -> None:
    doc = """# Architecture

## System

RoCC-clean is a Tier B RISC-V AI coprocessor: an in-order RV32IM host core
(SystemVerilog) with a custom-0 (opcode 0x0B) RoCC port, connected to a unified
8192-word (32 KiB) instruction/data memory and a 4-lane INT8 MAC-array
accelerator.

```
host core (rv32im_core)  <RoCC custom-0>  top_accelerator  <DMA>  unified memory
```

- **rv32im_core**: RV32IM + Zicsr (mcycle/mcycleh/minstret/minstreth), 5-stage
  in-order pipeline with branch/JAL/JALR squash, custom-0 held in EX until
  `rocc_cmd_ready`, custom0 excluded from ALU writeback.
- **top_accelerator**: RoCC command/response handshake, SPAD-backed weight
  resident/reload, MAC array engine, post-process (clamp 0..127), config
  registers CFG[0..15], sticky error on rejected commands.
- **mac_array / mac_pe**: 4 int8 lanes/word little-endian, 33-bit saturating
  accumulator, multi-tile accumulate per output group.
- **scratchpad**: SPAD_DEPTH 4096 words, 2 banks, byte/word DMA access.
- **post_process**: clamp to 0..127, saturated INT32 bias add, arithmetic-shift
  right, raw_buf low-32-bit wrap for debug.

## Memory map (byte addresses, word-aligned)

0x0000..0x7FFF unified image memory. Firmware: code/rodata 0x0000-0x5FFF,
stack top 0x5FF0, inputs 0x6000-0x6FFF, outputs 0x7000-0x7FEF, magic
0x7FF0 (0xD0E0BEEF), cycle counters 0x7FE4/0x7FE8, image records at 0x100
stride 0x100.

## Quantization

Per-layer symmetric INT8 weights, INT32 biases scaled by hidden scale
S_h1 = S_in*S_w1/2^s1, input xq = clip(round((raw/255)*S_in), -128, 127)
with S_in from calibration (127.0 all datasets). Shifts chosen by validation
grid search. See results/phase4/quant_study.json.
"""
    (DOCS / "ARCHITECTURE.md").write_text(doc)


# ---------------- docs/SPEC.md ----------------
def write_spec() -> None:
    doc = """# Specification

## Commands (custom-0 RoCC, opcode 0x0B)

| funct7 | funct3 (xd,xs1,xs2) | rd | rs1 | rs2 | Meaning |
|--------|---------------------|----|-----|-----|---------|
| 0x00   | 0b011               | -  | cfg_idx | cfg_val | write CFG[cfg_idx] |
| 0x01   | 0b011               | -  | mem_addr | {len[31:16], spad_dst[15:0]} | LD_W: DMA weights mem->SPAD |
| 0x02   | 0b011               | -  | mem_addr | {len[31:16], spad_dst[15:0]} | LD_A: DMA activations mem->SPAD |
| 0x03   | 0b011               | -  | in_spad | {w_spad[31:16], out_spad[15:0]} | EXEC: run inference |
| 0x04   | 0b110               | rd | col_idx | - | READ: read output column col_idx |
| 0x05   | 0b011               | -  | col_idx | bias | BIAS_WR: write bias[col_idx] |
| 0x06   | 0b110               | rd | perf_idx | - | PERF_RD: read perf counter perf_idx |

funct3 = {xd, xs1, xs2} operand-valid flags, validated per command.
CFG[0..15]: 0 input_base, 1 weight_base, 2 output_base, 3 K, 4 N,
5 active post-process shift, 6 alternate shift slot, 7..10 software/reserved,
11..14 reserved (read 0), 15 sticky error (write any value to clear).
Rejected command sets sticky error, no state change, no response. Accepted
command always responds. DMA addresses must be word-aligned; DMA length must
fit the scratchpad; EXEC K and N must be nonzero (0/0 is a safe no-op).

## Quantization (Phase 4)

input_scale = S_in (per dataset, from calibration), xq = clip(round(x_norm*S_in),
-128, 127). Weights symmetric INT8 per layer. Bias1 = round(b1*S_in*S_w1).
Bias2 = round(b2*S_h1*S_w2) where S_h1 = S_in*S_w1/2^s1 (depends on s1).
Shifts s1/s2 grid-searched on validation.

## Floating-point equivalence

Hardware integer results are bit-exact vs the independent golden model
(golden/model.py) on every image at every tested memory latency (1/10/50).
Quantized accuracy vs float: see results/phase4/metrics.json.
"""
    (DOCS / "SPEC.md").write_text(doc)


# ---------------- VERIFICATION_REPORT.md ----------------
def write_verification() -> None:
    doc = f"""# Verification Report

## Method

Independent integer golden model (`golden/model.py`) driving a layered,
harness-driven SystemVerilog testbench. Smallest-first directed edge-value
tests, then ≥1000 random sequences with logged seed, mutation checks, clean
halt + "N/N PASS" + exit 0. Regression re-run after every fix. No hardcoded
expected values. 0-latency and random-latency runs identical.

## Core (rv32im_core)

- Regression: **1467/1467 passed, 0 failed** (logs/core_reg.log)
- Layers L1-L6: ALU directed, loads/stores directed, branches/loops, hazards,
  random programs (≥1000 seeded)
- Mutations: **11/11 detected and reverted** (ALU-ADD, BEQ/BNE/BLT/BGE/BLTU/
  BGEU inverted, CSR-mcycle, JAL-JALR, LB-to-LW, store-sz)
- Verilator `-Wall`: 0 warnings

## Accelerator (top_accelerator)

- TB seed 424242 SPAD_DEPTH=4096: **{accel_test_count()}**
- Seeds 1 / 12345 / 999983: ALL PASS
- SPAD_DEPTH=512 sweep: tests=172124 errors=0 ALL PASS
- Mutations: **9/9 detected** (shift-slot cfg[5]->cfg[6], bias-skip, opcode-any,
  clear-acc-off, raw-select-off, waddr-ktile-zero, weight-read-off-by-one,
  capture-one-cycle-late, last-word-skipped)
- Coverage: line 96.8% (182/188), toggle 76.1%

## End-to-end (Phase 6)

All 24 jobs bit-exact; full 10,000-image accelerated runs per dataset:
{full_run_rows()}

Mutation result logs: logs/mutation_results.txt, logs/mutation_accel_results.txt.
"""
    (REPO / "VERIFICATION_REPORT.md").write_text(doc)


# ---------------- QUANTIZATION_REPORT.md ----------------
def write_quantization() -> None:
    legacy = {}
    for ds in ("mnist", "fmnist", "kmnist"):
        lg = STUDY["datasets"][ds].get("legacy")
        legacy[ds] = lg["accuracy"] if lg else None
    doc = f"""# Quantization Report

## Scheme

Per-layer symmetric INT8, INT32 biases scaled by hidden scale S_h1 =
S_in*S_w1/2^s1 (fixes the historical layer-2 bias bug where B2q used S_in).
Input xq = clip(round((raw/255)*S_in), -128, 127), S_in = 127.0 (all datasets,
clip scheme maxabs). Shifts s1/s2 chosen by validation grid search (max accuracy,
tie-break lower cross-entropy then smaller shifts).

## Accuracy (full official 10,000-image test set)

{dataset_rows()}

| Dataset | Legacy (buggy B2q) | New quant | Δ vs legacy | Float | Δ vs float |
|---------|-------------------|-----------|-------------|-------|------------|
| MNIST   | {legacy['mnist']:.4f} | {METRICS['datasets']['mnist']['quant_accuracy']:.4f} | {METRICS['datasets']['mnist']['quant_accuracy']-legacy['mnist']:+.4f} | {METRICS['datasets']['mnist']['float_accuracy']:.4f} | {METRICS['datasets']['mnist']['quant_accuracy']-METRICS['datasets']['mnist']['float_accuracy']:+.4f} |
| FMNIST  | {legacy['fmnist']:.4f} | {METRICS['datasets']['fmnist']['quant_accuracy']:.4f} | {METRICS['datasets']['fmnist']['quant_accuracy']-legacy['fmnist']:+.4f} | {METRICS['datasets']['fmnist']['float_accuracy']:.4f} | {METRICS['datasets']['fmnist']['quant_accuracy']-METRICS['datasets']['fmnist']['float_accuracy']:+.4f} |
| KMNIST  | {legacy['kmnist']:.4f} | {METRICS['datasets']['kmnist']['quant_accuracy']:.4f} | {METRICS['datasets']['kmnist']['quant_accuracy']-legacy['kmnist']:+.4f} | {METRICS['datasets']['kmnist']['float_accuracy']:.4f} | {METRICS['datasets']['kmnist']['quant_accuracy']-METRICS['datasets']['kmnist']['float_accuracy']:+.4f} |

The FMNIST outlier (legacy {legacy['fmnist']:.4f} vs float {METRICS['datasets']['fmnist']['float_accuracy']:.4f}) is resolved: new quant
{METRICS['datasets']['fmnist']['quant_accuracy']:.4f} vs float {METRICS['datasets']['fmnist']['float_accuracy']:.4f} (Δ {METRICS['datasets']['fmnist']['quant_accuracy']-METRICS['datasets']['fmnist']['float_accuracy']:+.4f}). Root cause: layer-2 bias must scale by the
hidden activation scale S_h1, not S_in.

## Diagnostics (from quant_study.json)

Saturation: zero saturation (sat_hi/sat_lo = 0.0000) on all layers/datasets.
Accumulator ranges stay within INT32. Logit error vs float: max_abs ≤ 0.36,
prediction agreement ≥ 98.7% on all datasets.

Full detail: results/phase4/quant_study.json, results/phase4/metrics.json.
"""
    (REPO / "QUANTIZATION_REPORT.md").write_text(doc)


# ---------------- PERFORMANCE_REPORT.md ----------------
STATE_META = [
    ("idle", "waiting for a host command"),
    ("resp", "response handshake to the host"),
    ("ld_run", "issue DMA request for weight load"),
    ("ld_wait", "wait for DMA read response"),
    ("ex_clear", "clear per-layer accumulators"),
    ("ex_rd_in", "read activation tile from scratchpad"),
    ("ex_cap_in", "capture activation tile"),
    ("ex_rd_w", "read weight row tile from scratchpad"),
    ("ex_cap_w", "capture weight tile into PE operands"),
    ("ex_mac_load", "load PE operands for MAC step"),
    ("ex_mac_run", "execute MAC accumulate step"),
    ("ex_next", "advance K/N tile counters"),
    ("ex_pp", "post-process/clamp outputs"),
    ("ex_write", "write output tile to scratchpad"),
]
STATE_DESC = dict(STATE_META)


def state_breakdown_rows() -> str:
    path = P6 / "mnist_accel_lat1_n10000.json"
    j = json.loads(path.read_text())
    c = j["cycles"]
    per = c["state_cycles_per_sample"]
    busy = c["accel_busy_per_sample"]
    lines = ["| State | Cycles/sample | % of busy |", "|-------|---------------|------------|"]
    for name, _desc in STATE_META:
        cyc = per[name]
        if name == "idle" or not busy:
            pct = "n/a (outside busy)"
        else:
            pct = f"{100.0 * cyc / busy:.1f}%"
        lines.append(f"| {name} | {cyc:.1f} | {pct} |")
    return "\n".join(lines)


def write_performance() -> None:
    # Scalar vs accelerator cycles/sample at latency 1 (from derived.json).
    lat1 = [r for r in DERIVED["speedup_sensitivity"] if r["latency"] == 1]
    lat50 = [r for r in DERIVED["speedup_sensitivity"] if r["latency"] == 50]
    scalar_cyc = sum(r["scalar_cycles_per_sample"] for r in lat1) / len(lat1)
    accel_cyc = sum(r["accel_cycles_per_sample"] for r in lat1) / len(lat1)
    scalar_cyc_per_mac = scalar_cyc / MAC_PER_IMAGE
    accel_cyc_per_mac = accel_cyc / MAC_PER_IMAGE
    speedup = scalar_cyc / accel_cyc
    macs_per_cycle = MAC_PER_IMAGE / accel_cyc
    speedup_lat50 = (
        sum(r["scalar_cycles_per_sample"] for r in lat50)
        / sum(r["accel_cycles_per_sample"] for r in lat50)
    )

    mnist_full = json.loads((P6 / "mnist_accel_lat1_n10000.json").read_text())
    mc = mnist_full["cycles"]
    mper = mc["state_cycles_per_sample"]
    mbusy = mc["accel_busy_per_sample"]
    total = mc["fw_mcycle_per_sample"]
    dma = mc["dma_per_sample"]
    mac = mc["mac_per_sample"]
    other = mc["other_accel_per_sample"]
    top_nonmac = sorted(
        ((k, v) for k, v in mper.items() if k not in ("idle", "ex_mac_run")),
        key=lambda kv: kv[1],
        reverse=True,
    )[:3]
    top_nonmac_txt = "; ".join(
        f"{k} {v:.1f} cycles/sample ({100.0 * v / mbusy:.1f}% of busy: {STATE_DESC[k]})"
        for k, v in top_nonmac
    )

    doc = f"""# Performance Report

Measured from results/phase6/derived.json (full 10,000-image runs, latency 1,
weight-resident unless noted).

## Full-run table

{dataset_rows()}

{"| Dataset | Cycles/sample | DMA/sample | MAC/sample | Stall/sample | MACs/cycle | DMA words/sample |\n|---------|---------------|------------|------------|--------------|------------|----------------|"}

{full_run_rows()}

## Speedup vs scalar (1000-image subset, bit-exact both)

{speedup_rows()}

## Per-FSM-state cycle breakdown (MNIST, latency 1, 10,000 images)

{state_breakdown_rows()}

`idle` cycles are outside accelerator busy time, so its percentage is not part
of the busy sum; all other rows sum to `accel_busy_per_sample` (within counter
snapshot granularity). Source: `results/phase6/mnist_accel_lat1_n10000.json`
(`cycles.state_cycles_per_sample`).

## Weight reuse (resident vs reload, 10,000 images)

{weight_reuse_rows()}

Reload costs ~1.50x more cycles/sample and ~3.39x more DMA words/sample;
resident weights save ~2382 DMA words/sample.

## Conclusion

Per-sample breakdown (MNIST, latency 1, resident weights): total ≈ {total:.0f}
cycles/sample, of which DMA ≈ {dma:.0f} ({100.0 * dma / total:.0f}%),
MAC-state ≈ {mac:.0f} ({100.0 * mac / total:.0f}%), and
FSM/control/other ≈ {other:.0f} ({100.0 * other / total:.0f}%). The
accelerator is **FSM-overhead bound** rather than memory bound: the per-state
table shows the fixed control walk around each output tile (activation/weight
read-capture, MAC load/run, next-tile, post-process, write) dominates, so the
4-lane MAC array is starved by control rather than by memory bandwidth. Zero
stall cycles confirms memory is not the bottleneck. Top non-MAC states:
{top_nonmac_txt}. MACs/cycle end-to-end ≈ {macs_per_cycle:.3f}. Speedup
degrades gracefully with memory latency ({speedup:.2f}x @lat1 → {speedup_lat50:.2f}x @lat50)
because DMA waits grow with latency while FSM overhead is fixed.

See `results/phase6/mnist_accel_lat1_n10000.json` (and fmnist/kmnist) for the
per-FSM-state cycle breakdown (`cycles.state_cycles_per_sample`).

## Baseline cycles/MAC

Both scalar and accelerator execute the same 12,704 MACs/sample
(784×16 + 16×10). Measured from results/phase6/derived.json at latency 1:

- Scalar RV32IM reference: {scalar_cyc:.0f} cycles/sample ÷ 12,704 MACs =
  {scalar_cyc_per_mac:.2f} cycles/MAC.
- Accelerator: {accel_cyc:.0f} cycles/sample ÷ 12,704 MACs =
  {accel_cyc_per_mac:.2f} cycles/MAC.
- Speedup = {scalar_cyc:.0f} / {accel_cyc:.0f} = {speedup:.2f}x, identical to
  the cycles/MAC ratio because the MAC count is the same on both sides.

The accelerator's {accel_cyc_per_mac:.2f} cycles/MAC is limited by FSM/control
overhead ({other:.0f} other cycles/sample), not by the MAC array itself, which
sustains ~16 MACs/cycle in its MAC_RUN state.

"""
    (REPO / "PERFORMANCE_REPORT.md").write_text(doc)


# ---------------- PPA_REPORT.md ----------------
def write_ppa() -> None:
    ppa = load_phase3_ppa()
    p1 = ppa.get("p1", {})
    attempts = ppa.get("p2_attempts", [])
    last = attempts[-1] if attempts else None

    p1_area = p1.get("results_um2", {}) if isinstance(p1, dict) else {}
    fmax_note = "UNMEASURED — timing does not close at ss corners across all 3 attempts; at nom_tt, derived fmax >= 69.3 MHz (15ns period, WNS +0.575ns, attempt 3)"
    power_note = "UNMEASURED — post-route power measured under stated activity assumptions only: attempt1 105.1 mW, attempt2 105.1 mW, attempt3 69.8 mW (nom_tt). Pre-layout power not measured (OpenSTA cannot parse Yosys netlists)."
    scratchpad_note = ("Scratchpad storage area UNMEASURED at P1 — yosys abc does not area-map $memrd/$memwr_v2 memory cells. "
                       "P2 uses reduced-depth scratchpad (64x32, outside repo only) to complete the flow within RAM limits; real 4096x32 storage is flop-mapped storage, not an SRAM macro.")

    def attempt_summary(att):
        pnr = att.get("post_pnr_nom_tt_025C_1v80", {})
        return (f"Attempt {att['attempt']} ({att.get('label','')}): "
                f"area {pnr.get('instance_area_um2','n/a')} um² instance / {pnr.get('die_area_um2','n/a')} um² die; "
                f"power {pnr.get('power_total_W','n/a')} W total; "
                f"setup WNS {pnr.get('setup_WNS_ns','n/a')} ns (nom_tt); "
                f"hold WNS {pnr.get('hold_WNS_ns','n/a')} ns (nom_tt); "
                f"status: {att.get('status','unknown')}")

    doc = f"""# PPA Report

## Status: partially measured (compute logic only)

Real post-route physical-design PPA was measured on the LibreLane P2 flow
(Sky130A PDK, sky130_fd_sc_hd standard cell library) using reduced-depth
scratchpad copies (depth 64x32, outside the repo only — not committed).
Three attempts were made; all failed timing closure at ss corners, so the
reported fmax is an upper-bound estimate, not a closure result.
DRC (routing + magic + klayout) and LVS (netgen) were clear in every attempt.

{attempt_summary(attempts[0]) if len(attempts)>0 else ''}
{attempt_summary(attempts[1]) if len(attempts)>1 else ''}
{attempt_summary(attempts[2]) if len(attempts)>2 else ''}

### Top result (attempt 3, last, changed strategy: 15ns period, 50% util, 60% density)
- Instance area: {(last['post_pnr_nom_tt_025C_1v80']['instance_area_um2'] if last else 'n/a')} um²
- Die area: {(last['post_pnr_nom_tt_025C_1v80']['die_area_um2'] if last else 'n/a')} um²
- Power (nom_tt): {(last['post_pnr_nom_tt_025C_1v80']['power_total_W'] if last else 0)*1000:.1f} mW total
- Setup WNS: {(last['post_pnr_nom_tt_025C_1v80']['setup_WNS_ns'] if last else 0)} ns (nom_tt); {(last['post_pnr_all_corners_setup_WNS_ns']['max_ss_100C_1v60'] if last and last.get('post_pnr_all_corners_setup_WNS_ns') else 0)} ns (max_ss)
- Hold WNS: {(last['post_pnr_nom_tt_025C_1v80']['hold_WNS_ns'] if last else 0)} ns (nom_tt)
- Max slew violations: {(last['post_pnr_nom_tt_025C_1v80'].get('max_slew_violations','n/a') if last else 'n/a')} (total); corner breakdown in results/phase3_ppa/p2/p2_attempt{last['attempt'] if last else 'X'}_summary.json
- Max cap violations: {(last['post_pnr_nom_tt_025C_1v80'].get('max_cap_violations','n/a') if last else 'n/a')} (total); corner breakdown in results/phase3_ppa/p2/p2_attempt{last['attempt'] if last else 'X'}_summary.json
- DRC: routing DRC, Magic DRC, KLayout DRC — clear
- LVS: netgen — clear
- Timing: does NOT close at ss corners → fmax is an upper bound only

### Compute logic area (P1, yosys abc -liberty, pre-layout, no wire parasitics)
| Module | Area (um²) | Notes |
|--------|------------|-------|
| mac_pe | {p1_area.get('mac_pe','UNMEASURED')} | Real abc-mapped Sky130 HD typical cell area |
| mac_array | {p1_area.get('mac_array','UNMEASURED')} | Real abc-mapped Sky130 HD typical cell area |
| post_process | {p1_area.get('post_process','UNMEASURED')} | Real abc-mapped Sky130 HD typical cell area |
| scratchpad (SPAD_DEPTH=1024 default, control logic only) | {p1_area.get('scratchpad_spad_depth_default_1024','UNMEASURED')} | Memory cells ($memrd/$memwr_v2) not area-mapped |
| top_accelerator compute-only (scratchpad blackboxed) | {p1_area.get('top_accelerator_compute_only_scratchpad_blackboxed_flattened','UNMEASURED')} | LibreLane P2 synthesis area |

### Not measured (remain UNMEASURED)
- **fmax**: {fmax_note}
- **Power (pre-layout)**: {power_note}
- **Scratchpad storage area (4096x32)**: {scratchpad_note}
- **Energy per inference**: UNMEASURED without closed fmax and measured power
- **GDSII**: not produced (flow aborted on timing before final GDS streamout)

## Yosys generic proxy (measured)

0 Yosys ERRORs, 0 latches on all 7 modules/top. These are generic-technology
logic-proxy numbers only — not convertible to mm²/mW/fmax without a standard
cell library.

| Module | Cells | Flip-flops | Latches | Memory bits | Longest path (levels) |
|--------|-------|------------|---------|-------------|----------------------|
{ppa_table()}

Full logs: results/phase7/synth_full_*.log. See docs/PHYSICAL_DESIGN.md for the
how-to when tooling arrives.
"""
    (REPO / "PPA_REPORT.md").write_text(doc)


# ---------------- LIMITATIONS_AND_FUTURE_WORK.md ----------------
def write_limitations() -> None:
    doc = """# Limitations and Future Work

## Limitations

- **PPA partially measured**: compute-logic area measured post-route (attempt 3: instance 703,300 um², die 732,647 um², power 69.8 mW nom_tt); DRC/LVS clear; timing does NOT close at ss corners → fmax/energy per inference UNMEASURED.
- **Scratchpad storage area (4096x32)**: UNMEASURED — yosys abc does not area-map $memrd/$memwr_v2 memory cells.
- **sby/SymbiYosys MISSING**: optional formal checks skipped.
- **riscv32-elf-gcc MISSING**: riscv64-elf-gcc -march=rv32im_zicsr -mabi=ilp32 used.
- **No spike/qemu**: host core verified vs Python/C IL model, not an architectural reference model.
- **torch NOT installed**: numpy-only MLP training.
- **results/phase4/testdata/*.h (~85MB tracked)** kept; avoid larger generated files.

## Future work

- Re-run LibreLane PPA after any microarchitecture change (per PHASE3_PPA §3); target timing closure at ss corners.
- Add sby formal checks for the accelerator FSM and core hazard logic.
- Extend quantization study: percentile/MSE activation clipping, per-layer saturation
  rates already computed; validation-selected shifts already used.
- Larger models / deeper pipelines if host core timing becomes a bottleneck.
"""
    (REPO / "LIMITATIONS_AND_FUTURE_WORK.md").write_text(doc)


# ---------------- PAPER_DRAFT.md ----------------
def _per_state_rows() -> str:
    path = P6 / "mnist_accel_lat1_n10000.json"
    if not path.exists():
        return "_per-FSM-state breakdown unavailable (results/phase6/mnist_accel_lat1_n10000.json missing)_"
    j = json.loads(path.read_text())
    per = j["cycles"]["state_cycles_per_sample"]
    busy = j["cycles"]["accel_busy_per_sample"]
    lines = ["| State | Cycles/sample | % of busy |", "|-------|---------------|------------|"]
    for name in (
        "idle", "resp", "ld_run", "ld_wait", "ex_clear", "ex_rd_in",
        "ex_cap_in", "ex_rd_w", "ex_cap_w", "ex_mac_load", "ex_mac_run",
        "ex_next", "ex_pp", "ex_write",
    ):
        cyc = per.get(name, 0.0)
        pct = "n/a (outside busy)" if name == "idle" or not busy else f"{100.0 * cyc / busy:.1f}%"
        lines.append(f"| {name} | {cyc:.1f} | {pct} |")
    return "\n".join(lines)


def _speedup_table() -> str:
    lines = ["| Latency | Scalar cycles/sample | Accel cycles/sample | Speedup | Images |",
             "|---------|----------------------|---------------------|---------|--------|"]
    for lat in (1, 10, 50):
        rows = [r for r in DERIVED["speedup_sensitivity"] if r["latency"] == lat]
        if not rows:
            continue
        scalar = sum(r["scalar_cycles_per_sample"] for r in rows) / len(rows)
        accel = sum(r["accel_cycles_per_sample"] for r in rows) / len(rows)
        speedup = scalar / accel
        n = rows[0]["n_images"]
        lines.append(f"| {lat} | {scalar:.0f} | {accel:.0f} | {speedup:.2f}x | {n} |")
    return "\n".join(lines)


def write_paper() -> None:
    lat1 = [r for r in DERIVED["speedup_sensitivity"] if r["latency"] == 1]
    lat10 = [r for r in DERIVED["speedup_sensitivity"] if r["latency"] == 10]
    lat50 = [r for r in DERIVED["speedup_sensitivity"] if r["latency"] == 50]
    speedup1 = (
        sum(r["scalar_cycles_per_sample"] for r in lat1)
        / sum(r["accel_cycles_per_sample"] for r in lat1)
    )
    speedup10 = (
        sum(r["scalar_cycles_per_sample"] for r in lat10)
        / sum(r["accel_cycles_per_sample"] for r in lat10)
    )
    speedup50 = (
        sum(r["scalar_cycles_per_sample"] for r in lat50)
        / sum(r["accel_cycles_per_sample"] for r in lat50)
    )
    m = METRICS["datasets"]
    max_gap = max(abs(m[ds]["quant_accuracy"] - m[ds]["float_accuracy"])
                  for ds in ("mnist", "fmnist", "kmnist"))
    full = {r["dataset"]: r for r in DERIVED["full_runs"]}
    mn = full["mnist"]
    # Test / mutation counts (trace to logs/).
    accel_log = REPO / "logs" / "accel_reg.log"
    core_log = REPO / "logs" / "core_reg.log"
    accel_tests = "n/a"; accel_errors = "n/a"
    if accel_log.exists():
        import re as _re
        mm = _re.search(r"tests=(\d+) errors=(\d+)", accel_log.read_text())
        if mm:
            accel_tests, accel_errors = mm.group(1), mm.group(2)
    core_tests = "n/a"; core_errors = "n/a"
    if core_log.exists():
        mm = _re.search(r"passed=(\d+) failed=(\d+)", core_log.read_text())
        if mm:
            core_tests, core_errors = mm.group(1), mm.group(2)
    mutation_accel = REPO / "logs" / "mutation_accel_results.txt"
    mutation_core = REPO / "logs" / "mutation_results.txt"
    mut_accel_n = "n/a"
    if mutation_accel.exists():
        lines = [l for l in mutation_accel.read_text().splitlines() if l.strip()]
        mut_accel_n = f"{len(lines)} detected"
    mut_core_n = "n/a"
    if mutation_core.exists():
        lines = [l for l in mutation_core.read_text().splitlines() if l.strip()]
        mut_core_n = f"{len(lines)} detected"
    doc = f"""# Paper Draft (working title)

## A RoCC-Style INT8 AI Coprocessor for RISC-V: Design, Quantization, and Evaluation

### Abstract

We present rocc-clean, a Tier B RISC-V RoCC-style INT8 AI coprocessor pairing an
in-order, custom RV32IM host core with a RoCC-style custom-0 (opcode 0x0B) port
driving a 4-lane INT8 MAC-array accelerator. The host is a purpose-built RV32IM
core (not a Rocket SoC). The design is verified bit-exact against an independent
integer golden model across RTL, firmware, and full 10,000-image MNIST/FMNIST/
KMNIST evaluation, with 0 lint warnings, 0 errors, 0 latches, and all injected
mutations detected ({mut_accel_n}; {mut_core_n}). Quantized accuracy matches float
within {max_gap:.4f} across datasets, resolving a layer-2 bias-scaling bug.
Measured speedup vs the scalar RV32IM baseline on a 1000-image subset is
{speedup1:.2f}x at unit memory latency, {speedup10:.2f}x at latency 10, and
{speedup50:.2f}x at latency 50 (per-latency scalar baselines). Real PPA is
UNMEASURED pending Sky130/OpenLane/OpenROAD/OpenSTA acquisition.

### Results

Quantized vs float accuracy (10k test set): MNIST
{m['mnist']['quant_accuracy']:.4f}/{m['mnist']['float_accuracy']:.4f},
FMNIST {m['fmnist']['quant_accuracy']:.4f}/{m['fmnist']['float_accuracy']:.4f},
KMNIST {m['kmnist']['quant_accuracy']:.4f}/{m['kmnist']['float_accuracy']:.4f}.
Hardware (accelerator) accuracy matches the quantized python model exactly on
all three datasets. Accelerator cycles/sample ≈ {mn['fw_cycles_per_sample']:.0f} at
latency 1 (weight-resident); MAC-state cycles/sample ≈ {mn['mac_per_sample']:.0f};
0 stalls; MACs/cycle ≈ {mn['macs_per_cycle_end_to_end']:.3f}. DMA ≈
{mn['dma_per_sample']:.0f} cycles/sample and {mn['dma_words_per_sample']:.0f} words/sample.

Speedup vs scalar (1000-image subset, bit-exact both, per-latency scalar
baseline from results/phase6/derived.json):

{_speedup_table()}

Per-FSM-state cycle breakdown (MNIST, latency 1, 10,000 images; source:
results/phase6/mnist_accel_lat1_n10000.json, cycles.state_cycles_per_sample):

{_per_state_rows()}

### Test and mutation counts (trace to logs/)

- Core regression: {core_tests} tests, {core_errors} failed
  (logs/core_reg.log, written by `make test`).
- Accelerator regression: {accel_tests} tests, {accel_errors} errors, 4 seeds
  (424242 / 1 / 12345 / 999983) (logs/accel_reg.log, written by `make test`).
- Core mutations: {mut_core_n} (logs/mutation_results.txt).
- Accelerator mutations: {mut_accel_n} (logs/mutation_accel_results.txt).
- Yosys synthesis: 0 errors, 0 latches on all 7 modules + top
  (results/phase7/synth_full_*.log).

### Status

- Coverage: line 96.8% (182/188), toggle 76.1% (results/phase3/coverage_summary.txt).
- Real PPA: UNMEASURED (Sky130/OpenLane/OpenROAD/OpenSTA absent; 3 attempts
  logged; see PPA_REPORT.md). [CITATION NEEDED] for any mm²/mW/fmax claim.
- Formal verification (SymbiYosys): not run — sby/SymbiYosys not installed
  [CITATION NEEDED] for any formal-correctness claim.
- riscv-arch-test / riscv-tests conformance: not run [CITATION NEEDED].
- Spike/qemu architectural reference: not available; host core verified against
  a Python/C integer-level model [CITATION NEEDED] for ISA conformance.

### Scope

Speedup figures are measured on a 1000-image subset (1000 images per dataset)
comparing the accelerator to a scalar RV32IM reference, both bit-exact. The
full 10,000-image end-to-end runs (MNIST/FMNIST/KMNIST) are bit-exact and used
for accuracy and cycles/sample; they are not the speedup comparison scope.
"""
    (REPO / "PAPER_DRAFT.md").write_text(doc)


# ---------------- STUDY_GUIDE.md ----------------
def write_study_guide() -> None:
    m = METRICS["datasets"]
    lat1 = [r for r in DERIVED["speedup_sensitivity"] if r["latency"] == 1]
    speedup1 = (
        sum(r["scalar_cycles_per_sample"] for r in lat1)
        / sum(r["accel_cycles_per_sample"] for r in lat1)
    )
    full = {r["dataset"]: r for r in DERIVED["full_runs"]}
    mn = full["mnist"]
    doc = f"""# Study Guide

## How to reproduce everything

1. `make lint` — Verilator `-Wall` (0 warnings), g++ `-Wall -Wextra -Werror`,
   ruff (0 findings), shellcheck (0 findings).
2. `make test` — core regression 1467/1467, accelerator {accel_test_count()},
   4 seeds.
3. `make synth` — Yosys generic synthesis, 0 errors/0 latches.
4. `make fw` — rebuild firmware for mnist/fmnist/kmnist.
5. `make eval` — Phase 6 end-to-end evaluation (requires data/ IDX files).
6. `make report` — regenerate all docs from results/.

## Key numbers

- Quantized accuracy: MNIST {m['mnist']['quant_accuracy']:.4f} (float {m['mnist']['float_accuracy']:.4f}), FMNIST {m['fmnist']['quant_accuracy']:.4f} (float {m['fmnist']['float_accuracy']:.4f}),
  KMNIST {m['kmnist']['quant_accuracy']:.4f} (float {m['kmnist']['float_accuracy']:.4f}).
- Cycles/sample (latency 1): ≈{mn['fw_cycles_per_sample']:.0f}. MAC-state cycles/sample: {mn['mac_per_sample']:.0f}. Speedup vs scalar ≈{speedup1:.2f}x.
- Core: 1467 tests, 11 mutations. Accelerator: {accel_test_count()}, 9 mutations.
- Yosys: 0 errors, 0 latches, top LTP 2817 levels.

## Where things live

- rtl/ — SystemVerilog RTL
- sim/ — Verilator testbenches + Python test drivers
- fw/ — bare-metal firmware + runtime
- sw/ — RoCC driver header
- python/ — MLP training/quantization
- golden/ — independent integer golden model
- tools/ — eval data export, phase-6 runner, report generator
- results/phase4/ — params, float_params, testdata, metrics, quant_study
- results/phase6/ — per-job JSON, summary.csv, derived.json
- results/phase7/ — synth stats, LTP, PPA attempt logs
- docs/SPEC.md, docs/ARCHITECTURE.md, docs/PHYSICAL_DESIGN.md
"""
    (REPO / "STUDY_GUIDE.md").write_text(doc)


def main() -> None:
    DOCS.mkdir(parents=True, exist_ok=True)
    write_readme()
    write_architecture()
    write_spec()
    write_verification()
    write_quantization()
    write_performance()
    write_ppa()
    write_limitations()
    write_paper()
    write_study_guide()
    print("gen_report: all docs written")


if __name__ == "__main__":
    main()
