# rocc-clean

A clean-room, zero-copied-source build of a tightly coupled RISC-V RoCC-style INT8 AI coprocessor, proven working with real measurements.

## Architecture
- 4x4 (parameterizable) output-stationary INT8 MAC array
- Dual-bank scratchpad with data reuse
- DMA fetch engine
- Fused post-processing (bias, arithmetic shift, ReLU, INT8 saturation)
- Custom-0 (opcode 0x0B) command interface
- RV32IM host core (Tier B) with mcycle/minstret and custom-0 command/response port

## Quick start
```
make lint        # Verilator lint (0 warnings)
make test        # Run simulation regression
make sim         # Build and run the top-level testbench
make synth       # Yosys generic synthesis
make report      # Generate docs from results/
make clean       # Remove build artifacts
make all         # lint + test + synth
```

## Repository layout
- `rtl/` — SystemVerilog (MAC array, scratchpad, DMA, post-process, top, host core)
- `python/` — build scripts, golden-model helpers
- `golden/` — independent Python golden model
- `sim/` — testbenbs and simulation drivers
- `fw/` — bare-metal RISC-V firmware (driver + accelerated + scalar baseline)
- `sw/` — host-side C driver header
- `docs/` — spec, architecture, reports (generated from `results/`)
- `results/` — JSON/CSV measurements (machine-readable)
- `logs/` — command output logs
- `synth/` — Yosys synthesis script

See `docs/SPEC.md` for the full specification and `BUILD_STATE.md` for the live build log.
