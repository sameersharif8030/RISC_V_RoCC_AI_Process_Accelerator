# PPA Report

## Status: partially measured (compute logic only)

Real post-route physical-design PPA was measured on the LibreLane P2 flow
(Sky130A PDK, sky130_fd_sc_hd standard cell library) using reduced-depth
scratchpad copies (depth 64x32, outside the repo only — not committed).
Three attempts were made; all failed timing closure at ss corners, so the
reported fmax is an upper-bound estimate, not a closure result.
DRC (routing + magic + klayout) and LVS (netgen) were clear in every attempt.

Attempt 1 (POST-ROUTE (PARASITICS INCLUDED), reduced-depth scratchpad 64x32 (outside repo only, not committed)): area 1004220 um² instance / n/a um² die; power 0.10512485355138779 W total; setup WNS -3.652767081087028 ns (nom_tt); hold WNS -0.4706833944714667 ns (nom_tt); status: FAILED — deferred timing errors (setup+hold violations across all corners), flow aborted before final metrics
Attempt 2 (POST-ROUTE (PARASITICS INCLUDED), reduced-depth scratchpad 64x32 (outside repo only, not committed)): area 1004220 um² instance / 1040120 um² die; power 0.10510659962892532 W total; setup WNS -3.6779096365029793 ns (nom_tt); hold WNS -0.7385789411336421 ns (nom_tt); status: FAILED — deferred timing errors (setup+hold violations across all corners), flow aborted before final metrics
Attempt 3 (POST-ROUTE (PARASITICS INCLUDED), reduced-depth scratchpad 64x32 (outside repo only, not committed)): area 703300 um² instance / 732647 um² die; power 0.06984717398881912 W total; setup WNS 0.5751 ns (nom_tt); hold WNS -0.661 ns (nom_tt); status: FAILED — deferred timing errors (setup+hold violations at ss corners; timing met at FF corners and at nom_tt), flow completed full physical flow then exited on deferred timing error

### Top result (attempt 3, last, changed strategy: 15ns period, 50% util, 60% density)
- Instance area: 703300 um²
- Die area: 732647 um²
- Power (nom_tt): 69.8 mW total
- Setup WNS: 0.5751 ns (nom_tt); -13.3357 ns (max_ss)
- Hold WNS: -0.661 ns (nom_tt)
- Max slew violations: 383 (total); corner breakdown in results/phase3_ppa/p2/p2_attempt3_summary.json
- Max cap violations: 55 (total); corner breakdown in results/phase3_ppa/p2/p2_attempt3_summary.json
- DRC: routing DRC, Magic DRC, KLayout DRC — clear
- LVS: netgen — clear
- Timing: does NOT close at ss corners → fmax is an upper bound only

### Compute logic area (P1, yosys abc -liberty, pre-layout, no wire parasitics)
| Module | Area (um²) | Notes |
|--------|------------|-------|
| mac_pe | 6298.5408 | Real abc-mapped Sky130 HD typical cell area |
| mac_array | 11165.7088 | Real abc-mapped Sky130 HD typical cell area |
| post_process | 2846.48 | Real abc-mapped Sky130 HD typical cell area |
| scratchpad (SPAD_DEPTH=1024 default, control logic only) | 1197.3984 | Memory cells ($memrd/$memwr_v2) not area-mapped |
| top_accelerator compute-only (scratchpad blackboxed) | UNMEASURED at P1 (abc -liberty fails on top_accelerator memory cells $memrd/$memwr_v2); value 256,877.616 from LibreLane P2 synthesis is used | LibreLane P2 synthesis area |

### Not measured (remain UNMEASURED)
- **fmax**: UNMEASURED — timing does not close at ss corners across all 3 attempts; at nom_tt, derived fmax >= 69.3 MHz (15ns period, WNS +0.575ns, attempt 3)
- **Power (pre-layout)**: UNMEASURED — post-route power measured under stated activity assumptions only: attempt1 105.1 mW, attempt2 105.1 mW, attempt3 69.8 mW (nom_tt). Pre-layout power not measured (OpenSTA cannot parse Yosys netlists).
- **Scratchpad storage area (4096x32)**: Scratchpad storage area UNMEASURED at P1 — yosys abc does not area-map $memrd/$memwr_v2 memory cells. P2 uses reduced-depth scratchpad (64x32, outside repo only) to complete the flow within RAM limits; real 4096x32 storage is flop-mapped storage, not an SRAM macro.
- **Energy per inference**: UNMEASURED without closed fmax and measured power
- **GDSII**: not produced (flow aborted on timing before final GDS streamout)

## Yosys generic proxy (measured)

0 Yosys ERRORs, 0 latches on all 7 modules/top. These are generic-technology
logic-proxy numbers only — not convertible to mm²/mW/fmax without a standard
cell library.

| Module | Cells | Flip-flops | Latches | Memory bits | Longest path (levels) |
|--------|-------|------------|---------|-------------|----------------------|
| mac_pe | 1958 | 32 | 0 | 0 | 165 |
| mac_array | 34127 | 640 | 0 | 0 | 287 |
| post_process | 969 | 9 | 0 | 0 | 79 |
| scratchpad | 1343 | 32 | 0 | 32768 | 3 |
| top_accelerator | 54212 | 1183 | 0 | 132864 | 756 |
| rv32im_core | 39403 | 472 | 0 | 1024 | 2393 |
| top | 94676 | 1769 | 0 | 396032 | 2817 |

Full logs: results/phase7/synth_full_*.log. See docs/PHYSICAL_DESIGN.md for the
how-to when tooling arrives.
