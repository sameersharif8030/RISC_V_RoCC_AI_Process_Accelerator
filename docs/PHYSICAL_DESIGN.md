# Physical Design / PPA Report

**Date:** 2026-12-30
**Repo:** rocc-clean (RISC-V RoCC-style INT8 AI coprocessor, Tier B)
**Status:** Partially measured (compute logic area; DRC/LVS clear; timing does not close at ss corners → fmax/energy UNMEASURED).

## 1. Tier P1 — post-synthesis mapped numbers (Sky130 HD, pre-layout)

Measured with Yosys 0.71 using `sky130_fd_sc_hd__tt_025C_1v80.lib.gz` and `abc -liberty` techmapping on `synth/rtl/` stripped copies (no RTL edits; only `$error`/assertion lines stripped). No wire parasitics.

| Module | Area (um²) | Notes |
|--------|------------|-------|
| mac_pe | 6,298.54 | Real abc-mapped Sky130 HD typical cell area |
| mac_array | 11,165.71 | Real abc-mapped Sky130 HD typical cell area |
| post_process | 2,846.48 | Real abc-mapped Sky130 HD typical cell area |
| scratchpad (SPAD_DEPTH=1024 default, control logic only) | 1,197.40 | Memory cells ($memrd/$memwr_v2) not area-mapped; true storage area UNMEASURED |

**Notes:**
- All areas are real abc-mapped Sky130 HD typical cell areas (corrected flow).
- Scratchpad storage bits ($memrd/$memwr_v2 memory cells) do not map to area via abc -liberty; true scratchpad storage area (4096x32 = 131,072 bits) is UNMEASURED at P1.
- All modules synthesized with 0 errors, 0 latches.
- Files: `results/phase3_ppa/p1/p1_summary.json`, `results/phase3_ppa/p1/yosys_p1_stdout.txt`, `results/phase3_ppa/p1/yosys_p1_stat_liberty.txt`

## 2. Tier P2 — LibreLane physical flow (post-route, reduced-depth scratchpad 64x32)

Reduced-depth scratchpad copies (`SPAD_DEPTH=64`, outside the repo only — not committed) were used so the flow fits RAM limits. Real scratchpad (4096x32) storage area reported separately at P1. LibreLane v3.1.0.dev8 performs yosys synthesis + OpenROAD PNR + STA + DRC + LVS.

### Attempt results (post-PNR, nom_tt 025C 1v80)

| Attempt | Clock period | Util | Density | Instance area (um²) | Die area (um²) | Power total (mW) | Setup WNS nom_tt (ns) | Setup WNS max_ss (ns) | Hold WNS worst (ns) | DRC/LVS | Timing |
|---------|--------------|------|---------|---------------------|----------------|------------------|-----------------------|-----------------------|---------------------|---------|--------|
| 1 | 10 ns | 35% | 50% | 1,004,220 | n/a | 105.1 | -3.6528 | -16.8743 | -1.0192 | routing/magic/klayout DRC clear, LVS clear | **FAILED** |
| 2 | 12 ns | 35% | 50% | 1,004,220 | 1,040,120 | 105.1 | -3.6779 | -16.8224 | -1.4820 | routing/magic/klayout DRC clear, LVS clear | **FAILED** |
| 3 | 15 ns | 50% | 60% | 703,300 | 732,647 | 69.8 | +0.5751 | -13.3357 | -1.3617 | routing/magic/klayout DRC clear, LVS clear | **FAILED** (ss corners) |

### Not measured (remain UNMEASURED)

- **fmax**: timing does not close at ss corners across all 3 attempts; at nom_tt (attempt 3, WNS +0.575ns, 15ns period) derived fmax >= 69.3 MHz (upper bound only).
- **Power (pre-layout)**: not measured; post-route nom_tt power: attempt1 105.1 mW, attempt2 105.1 mW, attempt3 69.8 mW (stated activity assumptions).
- **Scratchpad storage area (4096x32)**: UNMEASURED at P1 (yosys abc does not area-map memory cells).
- **Energy per inference**: UNMEASURED without closed fmax and measured power.
- **GDSII**: not produced (flow aborted on timing before final GDS streamout).

**Config:** `openlane_config.yaml` (outside repo): CLOCK_PERIOD 10/12/15 ns attempts 1/2/3, FP_CORE_UTIL 35/35/50, PL_TARGET_DENSITY_PCT 50/50/60, ERROR_ON_UNMAPPED_CELLS=false, SIGNOFF_SDC_FILE=/work/p2_top_accel.sdc (set_disable_timing removed for attempt 3).

**Files:** `results/phase3_ppa/p2/p2_attempt{1,2,3}_summary.json`

## 3. Formal verification

SymbiYosys (sby) is MISSING (`command -v sby` → not found). Optional formal checks are skipped and documented as unavailable; see LIMITATIONS.

## 4. How to run real PPA when tooling arrives

1. Install Sky130 PDK (e.g. via `volare add sky130`).
2. Install OpenLane or OpenROAD + OpenSTA.
3. Point `synth/` scripts at the PDK liberty files (`sky130_fd_sc_hd`) and run
   `yosys -p "synth -top top"` followed by `stat -liberty ...` for area.
4. Run OpenLane/OpenROAD for place & route, then OpenSTA for timing (fmax),
   power, DRC/LVS, and GDSII export.
5. Replace this UNMEASURED section with measured `results/phase7/ppa_measured.json`.

## 5. Summary

| Item | Status |
|------|--------|
| Yosys generic synthesis | PASS — 0 errors, 0 latches, all 7 modules/top |
| Real PPA (compute logic area) | MEASURED — post-route LibreLane attempt 3 |
| Real PPA (fmax/power/energy) | UNMEASURED — timing does not close at ss corners |
| DRC / LVS | MEASURED — clear in all 3 attempts |
| GDSII | UNMEASURED — not produced |
| Formal (sby) | Skipped — sby missing |
