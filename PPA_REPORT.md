# PPA Report

## Status: UNMEASURED

Real physical-design PPA (area/fmax/power/DRC/LVS/GDSII) is **UNMEASURED**.
Three time-boxed acquisition attempts were made and failed:

1. volare (PDK manager): NOT FOUND on PATH
2. openlane / openroad / opensta: ALL NOT FOUND on PATH
3. Sky130 PDK on filesystem: NOT FOUND

Evidence: results/phase7/ppa_attempt_0[1-3]*.log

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
