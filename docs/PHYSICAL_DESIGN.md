# Physical Design / PPA Report

**Date:** 2026-12-27
**Repo:** rocc-clean (RISC-V RoCC-style INT8 AI coprocessor, Tier B)
**Status:** Real PPA = **UNMEASURED**. Yosys generic cell/FF/latch/longest-path proxies only.

## 1. Acquisition attempts (time-boxed)

Per the build doc, up to 3 time-boxed attempts to obtain real physical-design
tooling (Sky130 PDK + OpenLane/OpenROAD/OpenSTA) were made before declaring
UNMEASURED. All three failed:

| # | Tooling | Method | Result | Evidence |
|---|---------|--------|--------|----------|
| 1 | volare (PDK manager) | `command -v volare` | NOT FOUND | `results/phase7/ppa_attempt_01_volare.log` |
| 2 | openlane / openroad / opensta | `command -v openlane openroad opensta` | ALL NOT FOUND | `results/phase7/ppa_attempt_02_openlane_openroad_opensta.log` |
| 3 | Sky130 PDK on filesystem | `find / -maxdepth 4 -name sky130*` + PDK dir checks | NOT FOUND | `results/phase7/ppa_attempt_03_sky130_pdk.log` |

**Verdict:** No place-and-route, STA, DRC, LVS, or GDSII flow is available.
Real area / fmax / power / DRC / LVS / GDSII cannot be measured. This gate is
recorded as **UNMEASURED** with the attempt logs above as evidence.

## 2. Yosys generic synthesis proxy (measured)

Yosys 0.66 is available and was used to synthesize every RTL module/top to a
gate-level netlist (proc → opt → fsm → opt → techmap → opt → flatten). Each run
completed with **0 Yosys ERRORs** and **0 latches** (PROC_DLATCH reported
"No latch inferred" for every sequential signal; no latches appear in any stat
table). `$error(...)` simulation assertions were stripped into `synth/rtl/*.sv`
copies so Yosys can elaborate; the committed RTL under `rtl/` is untouched.

Proxy results (local count, excluding submodules):

| Module | Cells | FFs | Latches | Memories | Longest topological path (levels) | Log |
|--------|-------|-----|---------|----------|-----------------------------------|-----|
| mac_pe | 1958 | 32 `$_SDFFE_PP0P_` | 0 | — | 165 | `results/phase7/synth_mac_pe.stat` |
| mac_array | 34127 | 640 `$_SDFFE_PP0P_` | 0 | — | 287 | `results/phase7/synth_mac_array.stat` |
| post_process | 969 | 9 `$_SDFFE_PP0P_` | 0 | — | 79 | `results/phase7/synth_post_process.stat` |
| scratchpad | 1343 | 32 `$_SDFF_PP0_` | 0 | 2 (32768 mem bits) | 3 | `results/phase7/synth_scratchpad.stat` |
| top_accelerator | 54212 | 1183 FFs | 0 | 7 (132864 mem bits) | 756 | `results/phase7/synth_top_accelerator.stat` |
| rv32im_core | 39403 | 471 FFs | 0 | 1 (1024 mem bits) | 2393 | `results/phase7/synth_rv32im_core.stat` |
| top (full SoC) | 94676 | 1708 FFs | 0 | 9 (396032 mem bits) | 2817 | `results/phase7/synth_top.stat` |

Full synthesis logs: `results/phase7/synth_full_*.log`.

### Proxy interpretation
- Cells/FFs are **generic-technology** counts (not Sky130-standard-cell area),
  so they cannot be converted to mm² or mW.
- Longest topological path is a **logic-depth proxy**, not a timing number; it
  cannot be converted to fmax without a standard-cell library and STA.
- Memory bits are declared block RAMs/SPADs; their physical area/power are
  technology-dependent.

## 3. Formal verification

SymbiYosys (sby) is MISSING (`command -v sby` → not found). Optional formal
checks are skipped and documented as unavailable; see LIMITATIONS.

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
| Real PPA (area/fmax/power) | UNMEASURED — tooling absent (3 attempts logged) |
| DRC / LVS / GDSII | UNMEASURED — tooling absent |
| Formal (sby) | Skipped — sby missing |
