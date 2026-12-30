#!/usr/bin/env python3
"""Render a Verilator VCD trace of a short accelerator run to SVG.

Reads ``trace_accel.vcd`` (produced by ``make wave`` via the -DTB_TRACE build
flag; the testbench checking logic is unchanged) and renders the key signals
of one inference (CFG, LD_W, LD_A, EXEC, READ) to ``docs/img/waveform.svg``.

The figure is labelled with the run, commit hash, and a legend explaining what
each signal group means. Nothing is hand-drawn: every trace value comes from
the VCD file.

Usage:
    python3 tools/render_wave.py <trace.vcd> [out.svg]
"""
from __future__ import annotations

import subprocess
import sys
from pathlib import Path

import matplotlib
import matplotlib.pyplot as plt
import numpy as np

matplotlib.use("Agg")

# Signals to render (group -> list of (signal_name, vcd_id)).
# VCD ids are the single-char references after the width in $var declarations.
SIGNAL_GROUPS = {
    "Clock / reset": ["clk", "reset"],
    "RoCC command (host -> accel)": ["rocc_cmd_valid", "rocc_cmd_ready", "rocc_cmd_funct7"],
    "RoCC response (accel -> host)": ["rocc_resp_valid", "rocc_resp_ready"],
    "DMA memory port": ["mem_req_valid", "mem_resp_valid"],
    "Accelerator datapath": ["mac_en", "spad_we"],
    "FSM state": ["state"],
}

def commit_hash() -> str:
    try:
        return subprocess.check_output(
            ["git", "rev-parse", "HEAD"], text=True
        ).strip()[:12]
    except (subprocess.CalledProcessError, FileNotFoundError, OSError):
        return "unknown"


def parse_vcd(path: Path) -> dict[str, list[tuple[int, object]]]:
    """Parse a Verilator VCD into {signal_name: [(time, value), ...]}."""
    text = path.read_text()
    lines = text.splitlines()

    # First pass: collect $var declarations -> id -> (name, width).
    var_by_id: dict[str, tuple[str, int]] = {}
    i = 0
    n = len(lines)
    while i < n:
        line = lines[i]
        if line.strip().startswith("$var"):
            parts = line.split()
            # $var <type> <width> <id> <name...> $end
            width = int(parts[2])
            vid = parts[3]
            name = " ".join(parts[4:-1])
            var_by_id[vid] = (name, width)
        i += 1

    # Second pass: walk $dumpvars timestamps and value changes.
    traces: dict[str, list[tuple[int, object]]] = {name: [] for name, _ in var_by_id.values()}
    time = 0
    i = 0
    while i < n:
        line = lines[i]
        if not line:
            i += 1
            continue
        if line.startswith("#"):
            time = int(line[1:])
        elif line.startswith(("b", "B")):
            # b<value> <id>
            parts = line[1:].split(None, 1)
            val_str = parts[0]
            vid = parts[1] if len(parts) > 1 else ""
            if vid in var_by_id:
                name, width = var_by_id[vid]
                val = int(val_str, 2)
                traces[name].append((time, val))
        elif line[0] in ("0", "1", "x", "z", "X", "Z"):
            # 1-bit: <val><id>
            val_ch = line[0]
            vid = line[1:]
            if vid in var_by_id:
                name, width = var_by_id[vid]
                val = 1 if val_ch == "1" else 0
                traces[name].append((time, val))
        i += 1

    return traces


def step_signal(times_vals: list[tuple[int, object]], t_end: int):
    """Convert (time, value) samples into step arrays for plotting."""
    if not times_vals:
        return np.array([0, t_end]), np.array([0, 0])
    times_vals = sorted(times_vals)
    times = [0]
    vals = [times_vals[0][1]]
    for t, v in times_vals:
        times.append(t)
        vals.append(v)
    times.append(t_end)
    vals.append(vals[-1])
    return np.array(times), np.array(vals, dtype=float)


def main() -> int:
    if len(sys.argv) < 2:
        print("Usage: render_wave.py <trace.vcd> [out.svg]", file=sys.stderr)
        return 2
    trace_path = Path(sys.argv[1])
    out_path = Path(sys.argv[2]) if len(sys.argv) > 2 else Path("docs/img/waveform.svg")
    if not trace_path.exists():
        print(f"trace not found: {trace_path}", file=sys.stderr)
        return 2

    traces = parse_vcd(trace_path)

    # Determine the time span.
    all_times = [t for tv in traces.values() for t, _ in tv]
    t_end = max(all_times) if all_times else 1

    # Pick which signals to plot (present in the trace).
    wanted = [s for group in SIGNAL_GROUPS.values() for s in group]
    present = {s: traces[s] for s in wanted if traces.get(s)}
    if not present:
        print("no renderable signals found in trace", file=sys.stderr)
        return 2

    # FSM state name map (matches rtl/top_accelerator.sv state_t enum order).
    STATE_NAMES = {
        0: "IDLE", 1: "RESP", 2: "LD_RUN", 3: "LD_WAIT",
        4: "EX_CLEAR", 5: "EX_RD_IN", 6: "EX_CAP_IN",
        7: "EX_RD_W", 8: "EX_CAP_W", 9: "EX_MAC_LOAD",
        10: "EX_MAC_RUN", 11: "EX_NEXT", 12: "EX_PP", 13: "EX_WRITE",
    }
    if "state" in present:
        sv, vv = step_signal(present["state"], t_end)
        vv = np.array([STATE_NAMES.get(int(v), f"S{int(v)}") for v in vv])
        # map names to small integers for plotting
        uniq = list(dict.fromkeys(vv))
        name_to_num = {name: k for k, name in enumerate(uniq)}
        state_num = np.array([name_to_num[v] for v in vv])
        present["state_num"] = [(t, v) for t, v in zip(sv, state_num)]

    groups = [g for g in SIGNAL_GROUPS if any(s in present for s in SIGNAL_GROUPS[g])]
    ng = len(groups)
    fig, axes = plt.subplots(ng, 1, figsize=(12, 1.6 * ng), sharex=True)
    if ng == 1:
        axes = [axes]

    cmap = plt.cm.tab10

    ax_idx = 0
    for g in groups:
        ax = axes[ax_idx]
        ax_idx += 1
        sigs = [s for s in SIGNAL_GROUPS[g] if s in present]
        for j, s in enumerate(sigs):
            tv = present[s]
            if s == "state_num":
                # handled specially below
                continue
            times, vals = step_signal(tv, t_end)
            color = cmap(j % 10)
            ax.step(times, vals, where="post", label=s, color=color, linewidth=1.4)
            # mark value changes with small dots
            if tv:
                ts, vs = zip(*sorted(tv))
                ax.scatter(ts, [float(v) for v in vs], s=8, color=color, zorder=3)
        if "state_num" in present:
            sv, vv = step_signal(present["state_num"], t_end)
            ax.step(sv, vv, where="post", label="state", color=cmap(4), linewidth=1.6)
            yticks = list(range(len(dict.fromkeys(
                [STATE_NAMES.get(int(v), f"S{int(v)}") for v in vv]
            ))))
            ylabels = list(dict.fromkeys(
                [STATE_NAMES.get(int(v), f"S{int(v)}") for v in vv]
            ))
            ax.set_yticks(yticks)
            ax.set_yticklabels(ylabels, fontsize=7)
        ax.set_ylabel(g, fontsize=8)
        ax.legend(loc="upper right", fontsize=6, ncol=2)
        ax.grid(True, alpha=0.3, linewidth=0.4)
        ax.set_xlim(0, t_end)
        ax.tick_params(labelsize=6)

    axes[-1].set_xlabel("time (ps)", fontsize=8)

    h = commit_hash()
    fig.suptitle(
        f"Accelerator waveform — run seed 424242 (CFG, LD_W, LD_A, EXEC, READ)  |  "
        f"commit {h}  |  trace: {trace_path.name}",
        fontsize=9,
    )
    fig.text(
        0.01, 0.02,
        "Signal groups: clk/reset = clock & reset; RoCC command = rocc_cmd_valid/rocc_cmd_ready/rocc_cmd_funct7 "
        "(funct7: CFG=0x00, LD_W=0x01, LD_A=0x02, EXEC=0x03, READ=0x04); "
        "RoCC response = rocc_resp_valid/rocc_resp_ready; DMA = mem_req_valid/mem_resp_valid; "
        "datapath = mac_en (MAC busy) / spad_we (scratchpad write); state = FSM state "
        "(IDLE/RESP/LD_RUN/LD_WAIT/EX_CLEAR/EX_RD_IN/EX_CAP_IN/EX_RD_W/EX_CAP_W/"
        "EX_MAC_LOAD/EX_MAC_RUN/EX_NEXT/EX_PP/EX_WRITE).",
        fontsize=6,
    )
    fig.tight_layout(rect=[0, 0.05, 1, 0.94])
    out_path.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(out_path, dpi=150)
    plt.close(fig)
    print(f"rendered {out_path} ({out_path.stat().st_size} bytes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
