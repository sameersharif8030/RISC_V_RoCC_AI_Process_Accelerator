# Limitations and Future Work

## Limitations

- **PPA UNMEASURED**: Sky130/OpenLane/OpenROAD/OpenSTA absent (3 attempts logged).
- **sby/SymbiYosys MISSING**: optional formal checks skipped.
- **riscv32-elf-gcc MISSING**: riscv64-elf-gcc -march=rv32im_zicsr -mabi=ilp32 used.
- **No spike/qemu**: host core verified vs Python/C IL model, not an architectural reference model.
- **torch NOT installed**: numpy-only MLP training.
- **results/phase4/testdata/*.h (~85MB tracked)** kept; avoid larger generated files.

## Future work

- Obtain Sky130 PDK + OpenLane/OpenROAD/OpenSTA for real PPA.
- Add sby formal checks for the accelerator FSM and core hazard logic.
- Extend quantization study: percentile/MSE activation clipping, per-layer saturation
  rates already computed; validation-selected shifts already used.
- Larger models / deeper pipelines if host core timing becomes a bottleneck.
