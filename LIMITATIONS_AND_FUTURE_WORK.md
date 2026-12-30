# Limitations and Future Work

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
