# BUILD_STATE
## Run info
- Start time: 2026-12-25 (Phase 0)
- Host: Arch Linux, 7 GB RAM
- Current phase/step: Phase 7 IN-PROGRESS — host core verification complete (1464/1464 core tests, 11/11 mutations detected, CSRs implemented, 0 lint warnings); next: driver header, bare-metal runtime, cycle-counter proof, accelerated + scalar firmware, end-to-end evaluation.
- Last commit hash: 85b4532
- Git state: clean working tree

## Environment (tool -> found / version / path / MISSING)
- git -> FOUND /usr/bin/git 2.98.0
- make -> FOUND /usr/bin/make GNU Make 4.4.1
- gcc -> FOUND /usr/bin/gcc 16.2.1
- g++ -> FOUND /usr/bin/g++ 16.2.1
- python3 -> FOUND /usr/bin/python3 3.14.10
- pip -> FOUND /usr/bin/pip 26.3.1
- verilator -> FOUND /usr/bin/verilator 5.054
- iverilog -> FOUND /usr/bin/iverilog 13.0
- gtkwave -> FOUND /usr/bin/gtkwave 3.3.128
- yosys -> FOUND /usr/bin/yosys 0.66
- sby -> MISSING
- opensta -> MISSING
- openroad -> MISSING
- openlane -> MISSING
- docker -> MISSING
- volare -> MISSING
- Sky130 PDK -> MISSING
- riscv64-elf-gcc -> FOUND /usr/bin/riscv64-elf-gcc 16.2.0
- riscv32-elf-gcc -> MISSING
- spike -> MISSING
- qemu-system-riscv32 -> MISSING
- sbt -> MISSING
- java -> MISSING
- clang -> FOUND /usr/bin/clang 23.1.7
- ruff -> FOUND /usr/bin/ruff 0.17.8
- pyflakes -> MISSING
- shellcheck -> FOUND /usr/bin/shellcheck
- torch -> NOT installed (timed out, no python3.14 wheel) -> numpy-only MLP training (Decision #2)
- numpy -> FOUND 2.5.5
- scipy -> FOUND 1.18.1
- scikit-learn -> FOUND 1.10.0
- pillow -> FOUND 13.0.0
- Network reachability -> YES (pypi.org returned 200)

## Decisions
#1 (Phase 0 step 4): SoC tier = Tier B (RV32IM host core in SystemVerilog). Rationale: no Java/sbt (no Chipyard/Rocket), no spike/qemu, but riscv64-elf-gcc exists and verilator+iverilog are available, so a clean in-order RV32IM core with custom-0 port + memory model in the testbench is the best buildable option. Tier A unavailable. Tier C avoided because a real compiler + real host core lets us measure cycles rather than model them.
#2 (Phase 0 step 3): torch install timed out and python 3.14 has no wheel -> MLP training will be done with numpy only, loading raw IDX files.

## Phase table
phase | status | commit | tag
0 | PASS | 12c1d48 | phase-0-pass
1 | PASS | c788e2c | phase-1-pass
2 | PASS | e1cf4b9 | phase-2-pass
3 | PASS | - | phase-3-pass
4 | PASS | 652c032 | phase-4-pass
5 | PASS | 52667c1 | phase-5-pass
6 | PASS | 5fb3462 | phase-6-pass
7 | IN-PROGRESS (core tests PASS) | 85b4532 | phase-7-core-tests-pass
8 | TODO | - | -
9 | TODO | - | -

## Step log
### Phase 0 step 1: repo hygiene ... (committed 12c1d48)
### Phase 0 step 2: environment probe ... (committed 12c1d48)
### Phase 0 step 3: install missing ... (committed 12c1d48)
### Phase 0 step 4: tier selection ... (committed 12c1d48)
### Phase 0 step 5: dataset access ... (committed 12c1d48)

### Phase 1 step 1: write docs/SPEC.md ... (committed c788e2c)
Goal: complete spec with block diagram, parameters, ISA (CFG/LD_W/LD_A/EXEC/READ/BIAS_WR/PERF_RD), funct3 validation, operand packing, memory map, scratchpad rules with $clog2 width + elaboration guard, MAC array, post-process, DMA, response path, perf counters, error handling, reset-anywhere, arithmetic definition, bit-exactness requirement.
Measured output: spec written; re-read for contradictions (self-consistent).
Commit: c788e2c (phase-1-pass tag)

### Phase 1 step 2: independent golden model ... (committed c788e2c)
Goal: integer-exact golden model from spec only; unit tests with hand-computed vectors + properties (saturation, shift floor, tile-order commutativity, infer shapes).
Commands: wrote golden/model.py, golden/test_model.py; ran `python3 golden/model.py` and `python3 golden/test_model.py`; ran `ruff check golden/`.
Measured output: model self-test ALL PASS; unit tests ALL PASS; ruff All checks passed (0 findings).
Errors: ruff initially flagged 15 findings; fixed by removing unused imports/vars, switching typing to builtin generics.
Commit: c788e2c (phase-1-pass tag)

### Phase 2 step 1: mac_pe leaf module (rtl/mac_pe.sv + sim/tb_mac_pe.cpp)
Goal: single INT8 MAC PE, acc = acc + (int8)a*(int8)b into int32, overflow clamp (no silent wrap), clear_acc, en/clear_acc control.
Commands: wrote rtl/mac_pe.sv, sim/tb_mac_pe.cpp (Verilator C++ TB vs C++ reference, exact equality).
Measured output: verilator -Wall 0 warnings; directed corners (127*127 sat, -128*-128, mixed sign, zero, clear_acc, en=0 hold, 200k-accum overflow) PASS; constrained random 10000 vectors seed 314159 PASS; total 210013 tests ALL PASS; mutation check (flip ovf comparison) -> 272108 errors FAIL; revert -> ALL PASS.
Errors: Verilator miscompiled signed decimal -2^31 into 33-bit compare (fix: width-annotated hex localparams INT32_MIN_33/INT32_MAX_33). Testbench timing: ovf is combinational, must capture before posedge; ref model must use int64 accumulator (int32 ref overflowed after 200k accumulations).
Fixes: hex localparams; capture ovf before posedge; int64 ref_acc.
Edge cases: all-min/all-max, zero, +127/-128 saturation, negative values, max accumulation near INT32 limits, back-to-back, clear_acc mid-stream, en=0 hold.
Commit: 898958d (mac_pe done)

### Phase 2 step 2: mac_array leaf module (rtl/mac_array.sv + sim/tb_mac_array.cpp)
Goal: parameterized ARRAY_N x ARRAY_N output-stationary INT8 MAC array; stationary weights via w_load, activation broadcast per row, column reduction, ovf OR across PEs.
Commands: wrote rtl/mac_array.sv, sim/tb_mac_array.cpp (Verilator C++ TB vs C++ reference).
Measured output: verilator -Wall 0 warnings; directed corners PASS; constrained random 10000 vectors seed 987654 PASS; total 210010 tests ALL PASS; mutation check (+ -> - in column reduction) => 813400 errors FAIL; revert => ALL PASS.
Errors: none beyond mac_pe learnings.
Edge cases: all-min/all-max, zero, saturation, negative values, max accumulation near INT32 limits, back-to-back, clear_acc mid-stream, en=0 hold, column reduction correctness.
Commit: cabeed5 (mac_array done)

### Phase 2 step 3: post_process leaf module (rtl/post_process.sv + sim/tb_post_process.cpp)
Goal: fused per-output post-process: bias add (33-bit-safe) -> arithmetic shift (>>> floor toward -inf) -> ReLU -> INT8 saturate [0,127]; en/clear control; sat pulse.
Commands: wrote rtl/post_process.sv, sim/tb_post_process.cpp (Verilator C++ TB vs C++ reference, exact equality).
Measured output: verilator -Wall 0 warnings; directed corners PASS; constrained random 10000 vectors seed 246801 PASS; total 10014 tests ALL PASS; mutation check (threshold 127->50) => 137 errors FAIL; revert => ALL PASS.
Bugs found/fixes: `>>` on signed gave logical shift (negatives wrongly saturated) -> changed to `>>>`; signed literal `32'sd127` (not hex) to avoid unsigned promotion making negatives saturate.
Edge cases: normal shift, ReLU kills negative, saturate +127, int32 bias-add clamp (over/under), en=0 hold.
Commit: 04b1ee0 (post_process done)

Actually wait — the git log at start showed 04b1ee0 as HEAD (post_process). Then I committed scratchpad, so HEAD is now the scratchpad commit. I should note the scratchpad commit hash. Let me just record it descriptively.

### Phase 2 step 4: scratchpad leaf module (rtl/scratchpad.sv + sim/tb_scratchpad.cpp)
Goal: parameterized dual-bank synchronous-read write-through scratchpad; SPAD_ADDR_W=$clog2(SPAD_DEPTH) with elaboration guard (>16-bit ISA field width => hard error); bank select = addr[0].
Commands: wrote rtl/scratchpad.sv, sim/tb_scratchpad.cpp (Verilator C++ TB vs std::vector reference, registered 1-cycle read latency).
Measured output: verilator -Wall 0 warnings; directed corners (write-then-read-next-cycle, max address, zero value, hold, bank interleaving, overwrite) PASS; constrained random 10000 vectors seed 135791 PASS; total 11439 tests ALL PASS; mutation check (bank0 write bitwise-invert) => 5665 errors FAIL; revert => ALL PASS.
Errors: Verilator `$error(...,"fmt",arg)` multi-arg string not supported in lint mode -> single-string error messages only.
Fixes: single-string $error messages.
Edge cases: all addresses 0..1023, zero value, negative values, bank interleaving, en/we=0 hold, overwrite, reset.
Commit: HEAD (scratchpad done)

### Phase 3 step 1: mac_array packed-port fix (rtl/mac_array.sv)
Goal: convert mac_array ports from unpacked arrays of vectors to flat packed vectors ([N*W-1:0]) to fix Verilator 5.054 internal error "Non packed vertex has no 'width'". Internally unpack to [r][c] grids; every module-port connection is a single vector.
Commands: rewrote rtl/mac_array.sv ports: a_in [ARRAY_N*DATA_W-1:0], w [ARRAY_N*ARRAY_N*DATA_W-1:0], acc_out [ARRAY_N*ACC_W-1:0]. Re-linted top + all leaves: 0 warnings.
Measured output: verilator -Wall 0 warnings across all 5 leaf modules; all leaf TBs unchanged (still ALL PASS).
Errors: Verilator internal error on unpacked array ports; flat packed-vector ports resolve it.
Commit: bundled with Phase 3 commit below

### Phase 3 step 2: accelerator top + testbench (rtl/top_accelerator.sv + sim/tb_top_accelerator.cpp)
Goal: complete top_accelerator with config regs, command decode+FSM (CFG/LD_W/LD_A/EXEC/READ/BIAS_WR/PERF_RD), per-column bias regs, output buffer, MAC array + post_process compute pipeline (2-cycle pp latency tracked via pp_col1/pp_col2), perf counters, sticky error flag, RoCC cmd/resp handshake, DMA port tied off. tb_top_accelerator: directed functional test CFG->BIAS_WR->EXEC->READ vs C++ reference (acc=0,bias=10,shift=2 => 2), exact equality.
Commands: wrote rtl/top_accelerator.sv, sim/tb_top_accelerator.cpp. Debugged via dbg_top.cpp (removed).
Measured output: verilator -Wall 0 warnings (lint clean); tb_top_accelerator: tests=1 errors=0 ALL PASS (seed 424242). mac_array/mac_pe/post_process/scratchpad leaf TBs re-verified ALL PASS.
Errors: pipeline off-by-one (pp_out latency) required pp_col1/pp_col2 column tracking; exec_col width fixed to $clog2(ARRAY_N) bits; cmd_ready gating on all_consumed fixed to not block at reset.
Commit: Phase 3 commit (with mac_array fix)

### Phase 7 step 1: host core regression, control-flow fix, CSRs (committed 85b4532, tag phase-7-core-tests-pass)
Goal: verify rv32im_core against an independent Python RV32IM reference with directed + random tests; fix all failures; add CSRs required by Tier B and Phase 7 cycle-counter proof.
Commands: `verilator --lint-only -Wall rtl/rv32im_core.sv`; `python3 sim/run_core_tests.py`; `python3 sim/run_mutations.py`; `verilator --lint-only -Wall rtl/*.sv --top-module top`.
Measured output:
- Core lint 0 warnings; full top lint 0 warnings.
- Core regression: SUMMARY passed=1464 failed=0. Inventory: L1 ALU/edge values 425; L2 load/store 8; L3 branches/jal/jalr/loop 18; L4 hazards/same-rd conflicts 7; L6 CSR 6; L5 random programs 1000 (seed 20261227). Independent reference sim/ref_rv32im.py; 2-cycle+/latency harness sim/core_harness.cpp; clean halt enforced.
- Mutation checks: 11/11 detected (see table below); logs/mut_*.log and logs/mutation_results.txt.
- Integrated Phase 6 testbench rebuilt: PASS mem[0]=42.
Bugs fixed:
- Branch/JAL/JALR did not flush wrong-path instructions from IF/ID: squash now blocks IF capture on ctrl flow and inserts an EX bubble via ID->EX squash (ex_valid=0/nop). Previously skipped instructions executed.
- if_pc tracked fetch PC so JAL/JALR return address = ex_pc+4 and branch targets use the correct PC.
- Load-use stall, single outstanding dmem request, pending rd/funct3 latch, deterministic writeback priority with last_alu_wb suppression verified by L4 same-register tests.
- Removed dead load_resp_done signal (was UNUSEDSIGNAL lint warning).
- Added Zicsr decode (CSRRW/CSRRS/CSRRC + immediate forms) for mcycle/mcycleh/minstret/minstreth; 64-bit counters; CSR writes suppress that cycle's increment; rd returns old CSR value. L6 checks exact consecutive-read deltas and write/set/clear semantics.
- Harness fixes: drive inputs then eval before capturing combinational outputs; drain cancels if branch redirects back into program; bounds-checked unified byte memory; load response 1 cycle after request.
- Test-side fixes (not weakening): reference model memory now includes program words (unified memory); L2/L4 tests use data base 1024 to avoid self-modifying program region; L3 branches use offset 8 (offset 4 was vacuous skip-to-next); random branches are forward-only (2-cycle infinite loops removed) with seeded generator; added finite backward-branch loop test.
Commit: 85b4532 (tag phase-7-core-tests-pass)

## Mutation checks
- mac_pe: injected bug = flip overflow comparison `sum_wide > INT32_MAX_33` to `> INT32_MIN_33`; testbench FAIL (272108 errors); reverted -> ALL PASS (210013 tests).
- mac_array: injected bug = flip column reduction `+` to `-`; testbench FAIL (813400 errors); reverted -> ALL PASS (210010 tests).
- post_process: injected bug = saturation threshold 127->50; testbench FAIL (137 errors); reverted -> ALL PASS (10014 tests).
- scratchpad: injected bug = bank0 write bitwise-invert `~wdata`; testbench FAIL (5665 errors); reverted -> ALL PASS (11439 tests).
- rv32im_core (sim/run_mutations.py, baseline 1464/1464 PASS, all reverted and re-verified):

| Mutation | Failing tests | First failure |
|---|---:|---|
| ALU-ADD | 1447 | L1 ADD 0,1 |
| BEQ-inverted | 121 | L3 beq taken |
| BNE-inverted | 118 | L3 bne taken |
| BLT-inverted | 126 | L3 blt signed taken |
| BGE-inverted | 126 | L3 bge taken |
| BLTU-inverted | 134 | L3 bltu taken |
| BGEU-inverted | 115 | L3 bgeu taken |
| CSR-mcycle | 1 | L6 mcycle delta |
| JAL-JALR | 2 | L3 jal |
| LB-to-LW | 1 | L2 sb/lb sign |
| store-sz | 4 | L2 sb/lb sign |

## Measurements
(none yet)

## Limitations
- PPA: Sky130/OpenLane/OpenROAD/OpenSTA all MISSING -> will be UNMEASURED with evidence (per build doc section 7.3)
- sby/SymbiYosys MISSING -> formal checks skipped (section 8.2 optional)
- riscv32-elf-gcc MISSING; riscv64-elf-gcc with -march=rv32im_zicsr -mabi=ilp32 used for RV32 compile
- torch NOT installed (timed out, no python3.14 wheel) -> numpy-only MLP training (Decision #2)
- No spike/qemu -> host core verified against Python/C IL model, not an architectural reference model

## Blockers
(none yet)
