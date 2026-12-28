#!/usr/bin/env python3
"""Run a full-system evaluation batch and check every image bit-exactly.

Invokes obj_dir_system/tb_system on a firmware binary and raw INT8 image stream,
parses the output, compares logits/predictions/outputs/hidden activations for
every image against the independent Python golden model (exact equality), and
writes a machine-readable JSON result with provenance. Exits nonzero on any
mismatch or malformed batch.

Usage example:
  tools/run_eval.py --dataset mnist --images build/eval/mnist_images.i8 \
    --labels build/eval/mnist_labels.u8 --bin fw/build/mnist/mlp_accel.bin \
    --mode accel --latency 1 --nimages 10000 \
    --out results/phase6/mnist_accel_lat1.json --raw build/eval/mnist_accel_full.txt
"""
from __future__ import annotations

import argparse
import json
import subprocess
import sys
import time
from pathlib import Path

import numpy as np

REPO = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(REPO / "golden"))
from model import infer, load_params, shift_arith_floor_vec

MAC_PER_IMAGE = 784 * 16 + 16 * 10  # 12704


def git_commit() -> str:
    try:
        out = subprocess.run(
            ["git", "rev-parse", "HEAD"],
            cwd=REPO,
            capture_output=True,
            text=True,
            check=True,
        )
        return out.stdout.strip()
    except (OSError, subprocess.SubprocessError):
        return "UNKNOWN"


def golden_hidden(images: np.ndarray, params) -> tuple[np.ndarray, np.ndarray, np.ndarray]:
    x = images.astype(np.int32)
    acc1 = x @ params[0].weights.astype(np.int32).T + params[0].bias.astype(np.int32)
    h1 = shift_arith_floor_vec(acc1, params[0].shift)
    h1 = np.maximum(h1, 0)
    h1 = np.clip(h1, 0, 127).astype(np.int8)
    logits, preds = infer(images, params)
    out = shift_arith_floor_vec(logits, params[1].shift)
    out = np.clip(np.maximum(out, 0), 0, 127).astype(np.int8)
    return h1, logits, out, preds


def parse_tb_output(path: Path, nimages: int) -> dict:
    batches = []
    imgs = {}
    malformed = []
    for line in path.read_text().splitlines():
        toks = line.split()
        if not toks:
            continue
        if toks[0] == "BATCH":
            # BATCH b cycles X magic M status S fw_delta D perf p0..p26
            # p0..p6 aggregate counters, p7..p26 per-FSM-state cycle counters.
            b = int(toks[1])
            cyc = int(toks[3])
            magic = int(toks[5])
            status = int(toks[7])
            fw_delta = int(toks[9])
            perf = [int(x) for x in toks[11:39]]
            if len(perf) < 7:
                malformed.append(f"BATCH missing perf counters: {line}")
                continue
            batches.append(
                {
                    "batch": b,
                    "tb_cycles": cyc,
                    "magic": magic,
                    "status": status,
                    "fw_delta": fw_delta,
                    "perf_busy": perf[0],
                    "perf_dma": perf[1],
                    "perf_mac": perf[2],
                    "perf_stall": perf[3],
                    "perf_cmds": perf[4],
                    "perf_words": perf[5],
                    "perf_error": perf[6],
                    "perf_state": perf[7:28] if len(perf) >= 28 else [],
                }
            )
        elif toks[0] == "ERROR":
            malformed.append(line)
        elif toks[0] == "IMG":
            idx = int(toks[1])
            pred = int(toks[3])
            li = toks.index("logits")
            oi = toks.index("outs")
            hi = toks.index("hidden")
            logits = [int(x) for x in toks[li + 1 : oi]]
            outs = [int(x) if int(x) < 128 else int(x) - 256 for x in toks[oi + 1 : hi]]
            hidden = [int(x) if int(x) < 128 else int(x) - 256 for x in toks[hi + 1 :]]
            if len(logits) != 10 or len(outs) != 10 or len(hidden) != 16:
                malformed.append(f"bad IMG field lengths: {line}")
                continue
            imgs[idx] = (pred, logits, outs, hidden)
    return {"batches": batches, "imgs": imgs, "malformed": malformed}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--dataset", required=True, choices=["mnist", "fmnist", "kmnist"])
    ap.add_argument("--images", required=True)
    ap.add_argument("--labels", required=True)
    ap.add_argument("--bin", required=True)
    ap.add_argument("--mode", required=True, choices=["accel", "scalar", "accel_reload"])
    ap.add_argument("--latency", type=int, default=1)
    ap.add_argument("--nimages", type=int, default=10000)
    ap.add_argument("--tb", default="obj_dir_system/tb_system")
    ap.add_argument("--max-cycles", type=int, default=2000000000)
    ap.add_argument("--seed", type=int, default=20261227)
    ap.add_argument("--out", required=True)
    ap.add_argument("--raw", required=True)
    ap.add_argument("--skip-run", action="store_true")
    args = ap.parse_args()

    out_path = Path(args.out)
    raw_path = Path(args.raw)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    raw_path.parent.mkdir(parents=True, exist_ok=True)

    images = np.fromfile(args.images, dtype=np.int8)
    if images.size % 784 != 0:
        raise SystemExit("images file not a multiple of 784 bytes")
    images = images.reshape(-1, 784)
    n_avail = images.shape[0]
    n = min(args.nimages, n_avail)
    images = images[:n]
    labels = np.fromfile(args.labels, dtype=np.uint8)[:n]
    if labels.size != n:
        raise SystemExit("labels file shorter than images")

    cmd = [
        args.tb,
        "--bin",
        args.bin,
        "--images",
        args.images,
        "--nimages",
        str(n),
        "--latency",
        str(args.latency),
        "--out",
        str(raw_path),
        "--tag",
        f"{args.dataset}_{args.mode}_lat{args.latency}",
        "--max-cycles",
        str(args.max_cycles),
    ]
    t0 = time.time()
    if not args.skip_run:
        r = subprocess.run(
            cmd, check=False, cwd=REPO, capture_output=True, text=True, timeout=3600
        )
        if r.returncode != 0:
            sys.stderr.write(r.stdout + r.stderr)
            raise SystemExit(f"tb_system failed rc={r.returncode}")
        if r.stderr.strip():
            sys.stderr.write(r.stderr)
    elapsed = time.time() - t0

    parsed = parse_tb_output(raw_path, n)
    if parsed["malformed"]:
        raise SystemExit("malformed output: " + "; ".join(parsed["malformed"][:3]))
    batches = parsed["batches"]
    imgs = parsed["imgs"]
    expected_batches = (n + 3) // 4
    if len(batches) != expected_batches:
        raise SystemExit(f"expected {expected_batches} batches, got {len(batches)}")
    for b in batches:
        if b["magic"] != 1 or b["status"] != 0 or b["perf_error"] != 0:
            raise SystemExit(f"bad batch status: {b}")
    if len(imgs) != n:
        raise SystemExit(f"expected {n} IMG lines, got {len(imgs)}")

    params = load_params(str(REPO / "results" / "phase4" / "params" / f"{args.dataset}.json"))
    h1_ref, logits_ref, outs_ref, preds_ref = golden_hidden(images, params)

    bit_exact = 0
    mismatches = []
    hw_preds = np.zeros(n, dtype=np.int64)
    for i in range(n):
        if i not in imgs:
            mismatches.append({"index": i, "reason": "missing IMG line"})
            continue
        pred, logits, outs, hidden = imgs[i]
        hw_preds[i] = pred
        ok = (
            pred == int(preds_ref[i])
            and logits == logits_ref[i].astype(int).tolist()
            and outs == outs_ref[i].astype(int).tolist()
            and hidden == h1_ref[i].astype(int).tolist()
        )
        if ok:
            bit_exact += 1
        elif len(mismatches) < 20:
            mismatches.append(
                {
                    "index": i,
                    "pred": pred,
                    "ref_pred": int(preds_ref[i]),
                    "logits": logits,
                    "ref_logits": logits_ref[i].astype(int).tolist(),
                }
            )

    if bit_exact != n:
        fail = {
            "dataset": args.dataset,
            "mode": args.mode,
            "latency": args.latency,
            "n_images": n,
            "bit_exact": bit_exact,
            "mismatches": mismatches,
        }
        out_path.write_text(json.dumps(fail, indent=2) + "\n")
        print(f"FAIL {args.dataset} {args.mode} lat={args.latency} {bit_exact}/{n} bit-exact")
        return 1

    # Metrics
    quant_acc = float(np.mean(preds_ref == labels.astype(np.int64)))
    hw_acc = float(np.mean(hw_preds == labels.astype(np.int64)))
    cm = np.zeros((10, 10), dtype=np.int64)
    for t, p in zip(labels.astype(int), hw_preds.astype(int)):
        cm[t, p] += 1
    phase4 = json.loads((REPO / "results" / "phase4" / "metrics.json").read_text())
    float_acc = float(phase4["datasets"][args.dataset]["float_accuracy"])
    quant_py_acc = float(phase4["datasets"][args.dataset]["quant_accuracy"])
    if n == 10000 and abs(quant_acc - quant_py_acc) > 1e-12:
        raise SystemExit(
            f"golden accuracy {quant_acc} disagrees with phase4 metrics {quant_py_acc}; "
            "check quantization formula"
        )
    if hw_acc != quant_acc:
        raise SystemExit("hardware accuracy differs from golden accuracy despite bit-exact check")

    sum_tb = sum(b["tb_cycles"] for b in batches)
    sum_fw = sum(b["fw_delta"] for b in batches)
    sums = {
        k: sum(b[k] for b in batches)
        for k in (
            "perf_busy",
            "perf_dma",
            "perf_mac",
            "perf_stall",
            "perf_cmds",
            "perf_words",
            "perf_error",
        )
    }
    # Per-FSM-state cycle totals across all batches.
    # 14 FSM states indexed 7..20 (selectors ROCC_PERF_STATE_IDLE..ROCC_PERF_STATE_EX_WRITE).
    # perf_state[0..13] = counters for those 14 states; perf_state[14..20] are reserved/extra.
    state_names = [
        "idle", "resp", "ld_run", "ld_wait", "ex_clear", "ex_rd_in",
        "ex_cap_in", "ex_rd_w", "ex_cap_w", "ex_mac_load", "ex_mac_run",
        "ex_next", "ex_pp", "ex_write",
    ]
    state_totals: dict[str, int | None] = {}
    # perf_state[0..6] = aggregate counters (duplicates of perf[0..6]).
    # perf_state[7..20] = state_cycles[0..13] for state_names[0..13].
    # Scalar firmware has no accelerator state counters; emit nulls there.
    have_state = (
        args.mode != "scalar"
        and bool(batches)
        and all(len(b["perf_state"]) >= 21 for b in batches)
    )
    if have_state:
        for i, sname in enumerate(state_names):
            state_totals[sname] = sum(b["perf_state"][i + 7] for b in batches)
        # Consistency: sum of busy-state counters must equal accel_busy_total.
        # Idle counter excluded; accel_busy_total = sum of per-batch perf_busy values.
        state_busy_sum = sum(state_totals[s] for s in state_names if s != "idle")
        accel_busy_total = sum(b["perf_busy"] for b in batches)
        if abs(state_busy_sum - accel_busy_total) > accel_busy_total * 0.05:
            print(f"WARNING: state cycle sum {state_busy_sum} != accel_busy_total {accel_busy_total} (>5%)", file=sys.stderr)
    else:
        for sname in state_names:
            state_totals[sname] = None
    result = {
        "dataset": args.dataset,
        "mode": args.mode,
        "firmware": args.bin,
        "latency": args.latency,
        "n_images": n,
        "n_batches": len(batches),
        "batch_size": 4,
        "bit_exact": bit_exact,
        "bit_exact_count": bit_exact,
        "bit_exact_total": n,
        "dataset_full_n": 10000,
        "subset": n < 10000,
        "mismatches": 0,
        "accuracy_float": float_acc,
        "accuracy_quantized_python": quant_acc,
        "accuracy_hardware": hw_acc,
        "confusion_matrix": cm.tolist(),
        "logits_max_abs_error": 0,
        "cycles": {
            "tb_cycles_total": sum_tb,
            "tb_cycles_per_sample": sum_tb / n,
            "fw_mcycle_total": sum_fw,
            "fw_mcycle_per_sample": sum_fw / n,
            "accel_busy_total": sums["perf_busy"],
            "accel_busy_per_sample": sums["perf_busy"] / n,
            "dma_per_sample": sums["perf_dma"] / n,
            "mac_per_sample": sums["perf_mac"] / n,
            "stall_per_sample": sums["perf_stall"] / n,
            "other_accel_per_sample": (sums["perf_busy"] - sums["perf_dma"] - sums["perf_mac"] - sums["perf_stall"]) / n,
            "host_overhead_per_sample": (sum_fw - sums["perf_busy"]) / n,
            "commands_total": sums["perf_cmds"],
            "commands_per_batch": sums["perf_cmds"] / len(batches),
            "dma_words_total": sums["perf_words"],
            "dma_words_per_batch": sums["perf_words"] / len(batches),
            "dma_words_per_sample": sums["perf_words"] / n,
            "state_cycles": {s: state_totals[s] for s in state_names},
            "state_cycles_per_sample": {
                s: (state_totals[s] / n if state_totals[s] is not None else None)
                for s in state_names
            },
        },
        "macs_per_image": MAC_PER_IMAGE,
        "macs_per_cycle_end_to_end": MAC_PER_IMAGE / (sum_fw / n),
        "macs_per_cycle_accel_mac_state": (
            (MAC_PER_IMAGE * n) / sums["perf_mac"] if sums["perf_mac"] else None
        ),
        "mac_array_peak_macs_per_cycle": 16,
        "elapsed_s": elapsed,
        "seed": args.seed,
        "command": " ".join(cmd),
        "git_commit": git_commit(),
    }
    out_path.write_text(json.dumps(result, indent=2) + "\n")
    print(
        f"PASS {args.dataset} {args.mode} lat={args.latency} n={n} "
        f"bit_exact={bit_exact}/{n} acc={hw_acc:.4f} "
        f"cycles/sample={result['cycles']['fw_mcycle_per_sample']:.2f} "
        f"wall={elapsed:.1f}s"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
