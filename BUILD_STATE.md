# BUILD_STATE
## Run info
- Start time: 2026-12-25 (Phase 0)
- Host: Arch Linux, 7 GB RAM
- Current phase/step: Phase 0 (in progress)
- Last commit hash: (none yet)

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
- torch -> INSTALL ATTEMPTED (timed out at 90s; externally-managed + no python3.14 wheel) -> NOT installed -> decision: numpy-only MLP training + raw IDX dataset loading (per env notes). Recorded as Decision #2.
- numpy -> FOUND 2.5.5
- scipy -> FOUND 1.18.1
- scikit-learn -> FOUND 1.10.0
- pillow -> FOUND 13.0.0
- Network reachability -> YES (pypi.org returned 200)

Network: yes

## Decisions
#1 (Phase 0 step 4): SoC tier = Tier B (RV32IM host core in SystemVerilog). Rationale: no Java/sbt (no Chipyard/Rocket), no spike/qemu/spike proxy, but riscv64-elf-gcc exists and verilator+iverilog are available, so a clean in-order RV32IM core with custom-0 port + memory model in the testbench is the best buildable option. Tier A unavailable. Tier C avoided because a real compiler + real host core lets us measure cycles rather than model them.
#2 (Phase 0 step 3): torch install timed out and python 3.14 has no wheel -> MLP training will be done with numpy only, loading raw IDX files. Logged in Limitations.

## Phase table
phase | status | commit | tag
0 | PASS | 12c1d48 | phase-0-pass
1 | PASS | - | -
2 | TODO | - | -
3 | TODO | - | -
4 | TODO | - | -
5 | TODO | - | -
6 | TODO | - | -
7 | TODO | - | -
8 | TODO | - | -
9 | TODO | - | -

## Step log
### Phase 0 step 1: repo hygiene ... (committed 12c1d48)

### Phase 0 step 2: environment probe ... (committed 12c1d48)

### Phase 0 step 3: install missing ... (committed 12c1d48)

### Phase 0 step 4: tier selection ... (committed 12c1d48)

### Phase 0 step 5: dataset access ... (committed 12c1d48)

### Phase 1 step 1: write docs/SPEC.md
Goal: complete spec with block diagram, parameters, ISA (CFG/LD_W/LD_A/EXEC/READ/BIAS_WR/PERF_RD), funct3 validation, operand packing, memory map, scratchpad rules with $clog2 width + elaboration guard, MAC array, post-process, DMA, response path, perf counters, error handling, reset-anywhere, arithmetic definition, bit-exactness requirement.
Commands: wrote docs/SPEC.md.
Measured output: spec written; re-read for contradictions (self-consistent).
Errors: none.
Fixes: none.
Edge cases: length==0 no-op, k_len==0 defined, out-of-range spad reject+error flag, misaligned mem addr reject, wrong opcode ignored.
Commit: pending (tag phase-1-pass)

### Phase 1 step 2: independent golden model (golden/model.py + golden/test_model.py)
Goal: integer-exact golden model from spec only; unit tests with hand-computed vectors + properties (saturation, shift floor, tile-order commutativity, infer shapes).
Commands: wrote golden/model.py, golden/test_model.py; ran `python3 golden/model.py` and `python3 golden/test_model.py`; ran `ruff check golden/`.
Measured output: model self-test ALL PASS; unit tests ALL PASS; ruff All checks passed (0 findings).
Errors: ruff initially flagged 15 findings (unused import struct, deprecated typing.List/Tuple, unused INT8_MAX/INT8_MIN, unused vars result/labels/preds, unsorted imports).
Fixes: removed struct import, switched typing to builtin generics, removed unused imports/vars, prefixed unused vars, removed placeholder var; ruff --fix handled safe ones, manual for the rest.
Edge cases: sat8(+/-128/127/0), shift floor toward -inf for negatives, post-process ReLU/saturation, accumulate preserve, tile-order commutativity, infer output shapes/dtypes.
Commit: pending (tag phase-1-pass)

### Phase 0 step 1: repo hygiene
Goal: .gitignore, README stub, BUILD_STATE.md, results/, logs/, Makefile with lint/test/sim/synth/report/clean/all targets.
Commands: wrote .gitignore, README.md, BUILD_STATE.md, Makefile; created dirs docs rtl python golden sim fw sw results logs synth tools .tmp .venv .tools data.
Measured output: all files created; dirs present.
Errors: none.
Fixes: none.
Edge cases: .gitignore excludes data/, build/, logs over 1MB, .venv, .tools, .tmp.
Commit: (pending)

### Phase 0 step 2: environment probe
Commands: command -v for git make gcc g++ python3 pip verilator iverilog gtkwave yosys sby opensta openroad openlane docker volare riscv64-elf-gcc riscv32-elf-gcc spike qemu-system-riscv32 sbt java clang ruff pyflakes shellcheck; python import numpy/scipy/sklearn/pillow; pip dry-run torch; network fetch pypi.org (200).
Measured output: full table in Environment section above; torch NOT installed; torch install dry-run failed (externally-managed env); venv created at .venv; pip install torch timed out at 90s.
Errors: none (informational only: missing tools listed).
Fixes: created .venv for local pip installs.
Edge cases: externally-managed PEP 668 -> used venv per rules.

### Phase 0 step 3: install missing
Strategies tried: venv-local pip for torch (timed out, no python3.14 wheel).
Outcome: torch NOT available -> numpy-only training decision (Decision #2). All other needed tools (numpy, scipy, sklearn, pillow, verilator, iverilog, yosys, riscv64-elf-gcc, ruff, shellcheck) already present.

### Phase 0 step 4: tier selection
Decision #1 = Tier B (RV32IM host core in SystemVerilog). Recorded above.

### Phase 0 step 5: dataset access
Probed direct downloads:
- MNIST train images: storage.googleapis.com/cvdf-datasets/mnist/train-images-idx3-ubyte.gz -> 200, 9,912,422 bytes
- MNIST t10k images: .../t10k-images-idx3-ubyte.gz -> 200, 1,648,877 bytes
- MNIST train labels: .../train-labels-idx1-ubyte.gz -> 200
- MNIST t10k labels: .../t10k-labels-idx1-ubyte.gz -> 200
- Fashion-MNIST train images: github.com/zalandoresearch/fashion-mnist/raw/master/data/fashion/train-images-idx3-ubyte.gz -> 200, 26,421,880 bytes
- Fashion-MNIST t10k images/labels -> 200
- KMNIST train/t10k images/labels: codh.rois.ac.jp/kmnist/dataset/kmnist/* -> 200
All three datasets reachable via direct download (fallback chain a/b works). Download will happen in Phase 4.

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

## Mutation checks
(none yet)

