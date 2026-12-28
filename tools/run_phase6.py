#!/usr/bin/env python3
"""Run Phase 6 end-to-end evaluation workloads in parallel.

Workloads per dataset:
  - full accelerated 10,000-image run at memory latency 1
  - full accelerated 10,000-image run with weight reload (-DRELOAD_WEIGHTS)
  - 1,000-image speedup subset for accel/scalar at latencies 1, 10, 50

Each job invokes tools/run_eval.py (bit-exact check against the golden model
on every image) and writes results/phase6/<name>.json. A summary CSV and a
derived-metrics JSON are generated at the end.
"""
from __future__ import annotations

import argparse
import concurrent.futures
import csv
import json
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
RESULTS = REPO / "results" / "phase6"
RAWDIR = REPO / "build" / "eval_runs"
DATASETS = ["mnist", "fmnist", "kmnist"]


def make_jobs(full_n: int, subset_n: int) -> list[dict]:
    jobs = []
    for ds in DATASETS:
        img = f"build/eval/{ds}_images.i8"
        lbl = f"build/eval/{ds}_labels.u8"
        fwdir = f"fw/build/{ds}"

        def add(mode: str, lat: int, n: int, binary: str, ds: str = ds,
                img: str = img, lbl: str = lbl, fwdir: str = fwdir) -> None:
            name = f"{ds}_{mode}_lat{lat}_n{n}"
            jobs.append(
                {
                    "name": name,
                    "dataset": ds,
                    "mode": mode,
                    "latency": lat,
                    "n": n,
                    "bin": f"{fwdir}/{binary}",
                    "images": img,
                    "labels": lbl,
                    "out": f"results/phase6/{name}.json",
                    "raw": f"build/eval_runs/{name}.txt",
                }
            )
        # Longest jobs first to balance the worker pool.
        add("scalar", 50, subset_n, "mlp_scalar.bin")
        add("accel_reload", 1, full_n, "mlp_accel_reload.bin")
        add("accel", 1, full_n, "mlp_accel.bin")
        add("scalar", 10, subset_n, "mlp_scalar.bin")
        add("scalar", 1, subset_n, "mlp_scalar.bin")
        add("accel", 50, subset_n, "mlp_accel.bin")
        add("accel", 10, subset_n, "mlp_accel.bin")
        add("accel", 1, subset_n, "mlp_accel.bin")
    return jobs


def run_job(job: dict) -> tuple[str, int, str]:
    out_path = REPO / job["out"]
    # Skip jobs whose output already exists and is valid (avoids redundant
    # re-runs when eval is interrupted and resumed; does not weaken tests —
    # each result is still bit-exact checked when first generated).
    if out_path.exists():
        try:
            existing = json.loads(out_path.read_text())
            if (
                existing.get("bit_exact") == existing.get("n_images")
                and existing.get("mode") == job["mode"]
                and existing.get("dataset") == job["dataset"]
                and existing.get("latency") == job["latency"]
            ):
                return job["name"], 0, f"cached {job['name']}"
        except (json.JSONDecodeError, OSError):
            pass  # stale/partial output -> re-run below
    cmd = [
        sys.executable,
        "tools/run_eval.py",
        "--dataset", job["dataset"],
        "--images", job["images"],
        "--labels", job["labels"],
        "--bin", job["bin"],
        "--mode", job["mode"],
        "--latency", str(job["latency"]),
        "--nimages", str(job["n"]),
        "--out", job["out"],
        "--raw", job["raw"],
    ]
    r = subprocess.run(
        cmd, check=False, cwd=REPO, capture_output=True, text=True, timeout=3600
    )
    return job["name"], r.returncode, (r.stdout + r.stderr).strip()


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--full-n", type=int, default=10000)
    ap.add_argument("--subset-n", type=int, default=1000)
    ap.add_argument("--workers", type=int, default=8)
    args = ap.parse_args()

    RESULTS.mkdir(parents=True, exist_ok=True)
    RAWDIR.mkdir(parents=True, exist_ok=True)
    jobs = make_jobs(args.full_n, args.subset_n)
    results: dict[str, dict] = {}
    failed = False
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.workers) as ex:
        futs = {ex.submit(run_job, j): j for j in jobs}
        for fut in concurrent.futures.as_completed(futs):
            job = futs[fut]
            name, rc, out = fut.result()
            print(f"[{name}] rc={rc} {out.splitlines()[-1] if out else ''}", flush=True)
            if rc != 0:
                print(out, file=sys.stderr)
                failed = True
                continue
            results[name] = json.loads((REPO / job["out"]).read_text())
    if failed:
        print("Phase 6 run FAILED; see logs above", file=sys.stderr)
        return 1

    # CSV summary of every result.
    cols = [
        "dataset", "mode", "latency", "n_images", "bit_exact", "accuracy_hardware",
        "accuracy_quantized_python", "accuracy_float", "fw_cycles_per_sample",
        "tb_cycles_per_sample", "accel_busy_per_sample", "dma_per_sample",
        "mac_per_sample", "stall_per_sample", "other_accel_per_sample",
        "host_overhead_per_sample", "commands_total", "dma_words_total",
        "dma_words_per_sample", "macs_per_cycle_end_to_end",
        "macs_per_cycle_accel_mac_state", "elapsed_s", "git_commit", "firmware",
    ]
    rows = []
    for ds in DATASETS:
        for mode in ("accel", "accel_reload", "scalar"):
            for lat in (1, 10, 50):
                for n in (args.full_n, args.subset_n):
                    name = f"{ds}_{mode}_lat{lat}_n{n}"
                    if name not in results:
                        continue
                    r = results[name]
                    c = r["cycles"]
                    rows.append(
                        {
                            "dataset": ds,
                            "mode": mode,
                            "latency": lat,
                            "n_images": r["n_images"],
                            "bit_exact": r["bit_exact"],
                            "accuracy_hardware": r["accuracy_hardware"],
                            "accuracy_quantized_python": r["accuracy_quantized_python"],
                            "accuracy_float": r["accuracy_float"],
                            "fw_cycles_per_sample": c["fw_mcycle_per_sample"],
                            "tb_cycles_per_sample": c["tb_cycles_per_sample"],
                            "accel_busy_per_sample": c["accel_busy_per_sample"],
                            "dma_per_sample": c["dma_per_sample"],
                            "mac_per_sample": c["mac_per_sample"],
                            "stall_per_sample": c["stall_per_sample"],
                            "other_accel_per_sample": c["other_accel_per_sample"],
                            "host_overhead_per_sample": c["host_overhead_per_sample"],
                            "commands_total": c["commands_total"],
                            "dma_words_total": c["dma_words_total"],
                            "dma_words_per_sample": c["dma_words_per_sample"],
                            "macs_per_cycle_end_to_end": r["macs_per_cycle_end_to_end"],
                            "macs_per_cycle_accel_mac_state": r["macs_per_cycle_accel_mac_state"],
                            "elapsed_s": r["elapsed_s"],
                            "git_commit": r["git_commit"],
                            "firmware": r["firmware"],
                        }
                    )
    with open(RESULTS / "summary.csv", "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=cols)
        w.writeheader()
        for row in rows:
            w.writerow(row)

    def get(ds: str, mode: str, lat: int, n: int) -> dict:
        return results[f"{ds}_{mode}_lat{lat}_n{n}"]

    derived = {"full_runs": [], "speedup_sensitivity": [], "weight_reuse": []}
    for ds in DATASETS:
        full = get(ds, "accel", 1, args.full_n)
        derived["full_runs"].append(
            {
                "dataset": ds,
                "n_images": full["n_images"],
                "bit_exact": full["bit_exact"],
                "accuracy_hardware": full["accuracy_hardware"],
                "accuracy_quantized_python": full["accuracy_quantized_python"],
                "accuracy_float": full["accuracy_float"],
                "fw_cycles_per_sample": full["cycles"]["fw_mcycle_per_sample"],
                "tb_cycles_per_sample": full["cycles"]["tb_cycles_per_sample"],
                "dma_per_sample": full["cycles"]["dma_per_sample"],
                "mac_per_sample": full["cycles"]["mac_per_sample"],
                "stall_per_sample": full["cycles"]["stall_per_sample"],
                "other_accel_per_sample": full["cycles"]["other_accel_per_sample"],
                "host_overhead_per_sample": full["cycles"]["host_overhead_per_sample"],
                "macs_per_cycle_end_to_end": full["macs_per_cycle_end_to_end"],
                "dma_words_per_sample": full["cycles"]["dma_words_per_sample"],
            }
        )
        for lat in (1, 10, 50):
            a = get(ds, "accel", lat, args.subset_n)
            s = get(ds, "scalar", lat, args.subset_n)
            derived["speedup_sensitivity"].append(
                {
                    "dataset": ds,
                    "latency": lat,
                    "n_images": args.subset_n,
                    "accel_cycles_per_sample": a["cycles"]["fw_mcycle_per_sample"],
                    "scalar_cycles_per_sample": s["cycles"]["fw_mcycle_per_sample"],
                    "speedup": (
                        s["cycles"]["fw_mcycle_per_sample"]
                        / a["cycles"]["fw_mcycle_per_sample"]
                    ),
                    "accel_bit_exact": a["bit_exact"],
                    "scalar_bit_exact": s["bit_exact"],
                }
            )
        res = get(ds, "accel", 1, args.full_n)
        rel = get(ds, "accel_reload", 1, args.full_n)
        derived["weight_reuse"].append(
            {
                "dataset": ds,
                "n_images": rel["n_images"],
                "resident_cycles_per_sample": res["cycles"]["fw_mcycle_per_sample"],
                "reload_cycles_per_sample": rel["cycles"]["fw_mcycle_per_sample"],
                "cycle_ratio_reload_over_resident": (
                    rel["cycles"]["fw_mcycle_per_sample"]
                    / res["cycles"]["fw_mcycle_per_sample"]
                ),
                "resident_dma_words_per_sample": res["cycles"]["dma_words_per_sample"],
                "reload_dma_words_per_sample": rel["cycles"]["dma_words_per_sample"],
                "dma_words_saved_per_sample": (
                    rel["cycles"]["dma_words_per_sample"]
                    - res["cycles"]["dma_words_per_sample"]
                ),
                "reload_bit_exact": rel["bit_exact"],
            }
        )
    (RESULTS / "derived.json").write_text(json.dumps(derived, indent=2) + "\n")
    print(f"Wrote {len(rows)} summary rows and derived.json")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
