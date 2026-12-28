# BUILD_STATE
## Run info
- Start time: 2026-12-25 (Phase 0)
- Host: Arch Linux, 7 GB RAM
- Current phase/step: Phase 9 complete — TASKS 1–4 done; final clean regression and v3.0-prep tag pending.
- Last commit hash: 0eafa1a (TASK 3); HEAD ahead of origin/main by 4 commits (not pushed).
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
#3 (Phase 4): input quantization is `clip(round(raw_uint8/255 * input_scale), -128, 127)` with input_scale from the same calibration that drives golden evaluation (127.0 for all datasets). The historical `round(X*255)-128` formula was wrong for this architecture — it produced quant accuracy far below quant-model accuracy (e.g. FMNIST 0.3944 vs 0.5807). Fixed in python/train_mlp.py and tools/export_eval_data.py; old max-abs bias-scale params kept in .tmp/legacy_params for the before/after comparison.
#4 (Phase 4 study): per-layer symmetric INT8 weights, INT32 biases scaled so bias2 depends on s1 (hidden scale S_h1 = S_in*S_w1/2^s1), shifts chosen by grid search on validation (max accuracy, tie-break lower cross-entropy then smaller shifts). Clip scheme = maxabs for all datasets; resolved FMNIST outlier (quant 0.6905 vs float 0.6938).

## Phase table
phase | status | commit | tag
0 | PASS | 12c1d48 | phase-0-pass
1 | PASS | c788e2c | phase-1-pass
2 | PASS | e1cf4b9 | phase-2-pass
3 | PASS | dc70020 | phase-3-pass
4 | PASS | a388b15 | phase-4-pass
5 | PASS | 5fb3462 | phase-5-pass
6 | PASS | 5fb3462 | phase-6-pass
7 | MEASURED (uncommitted) | a388b15 | - (synth: 0 errors/0 latches all 7 modules; PPA UNMEASURED)
8 | MEASURED (uncommitted) | a388b15 | - (Makefile rewritten: lint/test/sim/synth/fw/eval/report/clean/cloned all pass)
9 | MEASURED (uncommitted) | a388b15 | - (gen_report.py + audit_docs.py implemented; 10 docs generated; audit 0 findings)

## Step log
### Phase 0 step 1-5: repo hygiene, environment probe, install missing, tier selection, dataset access ... (committed 12c1d48)
### Phase 1 step 1-2: spec + independent golden model ... (committed c788e2c)
### Phase 2 steps 1-4: mac_pe / mac_array / post_process / scratchpad leaf modules ... (committed 898958d, cabeed5, 04b1ee0, e1cf4b9)
### Phase 3 step 1: mac_array packed-port fix (bundled)
### Phase 3 step 2: accelerator top + expanded TB ... (committed dc70020)
### Phase 3 step 3 (gate): coverage report + SPAD_DEPTH=512 sweep + mutation checks ... (committed dc70020)
### Phase 4 rework: input-quantization alignment + quantization study ... (committed a388b15)
### Phase 5/6 gate: driver/firmware/system harness already committed at dc70020; Phase 6 full eval now measured at a388b15

### Phase 3 gate (real measured results)
- verilator --lint-only -Wall rtl/top_accelerator.sv mac_pe.sv mac_array.sv post_process.sv scratchpad.sv: 0 warnings
- sim/tb_top_accelerator.cpp seed 424242 SPAD_DEPTH=4096: SUMMARY tests=171080 errors=0 random_sequences=2100 ALL PASS
- sim/tb_top_accelerator.cpp seed 1 / 12345 / 999983 SPAD_DEPTH=4096: ALL PASS (tests=170611/166662/168363)
- sim/tb_top_accelerator.cpp seed 424242 SPAD_DEPTH=512 (--GSPAD_DEPTH=512 + -DSPAD_DEPTH=512): SUMMARY tests=172124 errors=0 random_sequences=2100 ALL PASS
- Coverage: --coverage-line --coverage-toggle build at obj_dir_accel_cov; results/phase3/coverage.dat + coverage.info + annotated coverage/
  - line: 96.8% (182/188); toggle: 76.1% (5196/6826); lines with all points covered 91.4% (486/532)
  - Uncovered lines: port decls mem_req_wen/mem_req_wdata (tied off), mac_ovf (latched error OR, never observed because arithmetic never overflows in valid range), default: resp_data_reg, default: state (dead default cases), ST_EX_CAP_W label (fall-through alias of ST_EX_RD_W). All justified: control/tie-off/dead defaults/infeasible overflow path.
- 6 accelerator mutations all detected and reverted (logs/mutation_accel_results.txt, logs/mut_accel_*.log):
  - shift-slot (cfg[5]->cfg[6]): 13167 errors detected
  - bias-skip (bias=0): 15125 errors detected
  - opcode-any (opcode_ok=1): 896 errors detected
  - clear-acc-off: 24348 errors detected
  - raw-select-off: 27119 errors detected
  - waddr-ktile-zero: 25966 errors detected
- Full failure list: logs/accel_tb.log, logs/accel_tb_spad512.log

### Phase 4 rework (real measured results)
- python/train_mlp.py re-written: per-scheme clip search (maxabs/p99.9/p99.5/mse), bias2 scaled by hidden scale (S_h1 = S_in*S_w1/2^s1), validation shift search, full-test-set accuracy per scheme, logit-error vs float, saturation rates, accumulator ranges, legacy before/after comparison against .tmp/legacy_params (old max-abs bias-scale params).
- ruff check python/train_mlp.py tools/export_eval_data.py: 0 findings
- ruff check golden/: 0 findings; python3 golden/model.py and golden/test_model.py: ALL PASS
- Results saved results/phase4/params/<ds>.json (weights+bias+shift+input_scale+clip_scheme), results/phase4/float_params/<ds>.npz, results/phase4/testdata/<ds>_test.h, results/phase4/metrics.json, results/phase4/quant_study.json
- Before/after quant accuracy (full official test set):
  - MNIST: float 0.8676, quant-after 0.8653 (legacy-before 0.8448), shifts l1=13 l2=6, scheme maxabs
  - FMNIST: float 0.6938, quant-after 0.6905 (legacy-before 0.5807 — OUTLIER RESOLVED), shifts l1=13 l2=9, scheme maxabs
  - KMNIST: float 0.6196, quant-after 0.6177 (legacy-before 0.5894), shifts l1=13 l2=6, scheme maxabs
- tools/export_eval_data.py now applies input_scale from params JSON (round(raw/255 * input_scale)); export matches golden infer exactly (verified for all 3 datasets on full 10k test set)

### Phase 7 gate (real measured results, uncommitted)
- synth/synth_<top>.tcl per module; Yosys 0.66 proc/opt/fsm/techmap/flatten
- 0 Yosys ERRORs, 0 latches on all 7 modules/top (PROC_DLATCH "No latch inferred" everywhere)
- Proxy: mac_pe 1958 cells/32 FF/LTP165; mac_array 34127/640/287; post_process 969/9/79;
  scratchpad 1343/32/3 (2 memories 32768 bits); top_accelerator 54212/1183/756 (7 memories 132864 bits);
  rv32im_core 39403/472/2393 (1 memory 1024 bits); top 94676/1769/2817 (9 memories 396032 bits)
- Logs: results/phase7/synth_full_*.log + synth_*.stat + synth_*_ltp.txt
- docs/PHYSICAL_DESIGN.md written with UNMEASURED real-PPA verdict + 3 attempt logs
- 3 PPA acquisition attempts FAILED: volare NOT FOUND; openlane/openroad/opensta ALL NOT FOUND; Sky130 PDK NOT FOUND on filesystem
- sby/SymbiYosys MISSING -> formal checks skipped/documented

### Phase 8 gate (real measured results, uncommitted)
- Makefile rewritten: lint/test/sim/synth/fw/eval/report/clean/clean-clone targets
- make lint: verilator -Wall 0 warnings all modules/top; g++ -Wall -Wextra -Werror TBs clean; ruff 0; shellcheck 0
- make test: core 1467/1467; accel 171080/0 seeds 424242/1/12345/999983 + SPAD512
- make synth: 0 errors/0 latches all modules
- make clean-clone: fresh .tmp/cc clone lint+test ALL PASS (no datasets required)
- Removed stale sim/tb_top.cpp; sim/tb_core_harness.cpp referenced correctly
- tools/parse_synth_stats.py added

### Phase 9 gate (real measured results, uncommitted)
- tools/gen_report.py: generates README.md, docs/ARCHITECTURE.md, docs/SPEC.md,
  VERIFICATION_REPORT.md, QUANTIZATION_REPORT.md, PERFORMANCE_REPORT.md,
  PPA_REPORT.md, LIMITATIONS_AND_FUTURE_WORK.md, PAPER_DRAFT.md, STUDY_GUIDE.md
  solely from results/
- tools/audit_docs.py: numbers trace to results/logs, test counts match logs,
  no stale TODO/TBD/placeholder, paths/commands exist -> 0 findings
- All 10 docs generated; ruff clean on gen_report.py + audit_docs.py

### Phase 5 gate (committed at dc70020; re-verified after fw rebuild)
- fw builds 0 warnings (-Wall -Wextra -Werror -O2) for mnist/fmnist/kmnist: mlp_accel, mlp_scalar, cycle_proof, mlp_accel_reload (-DRELOAD_WEIGHTS)
- sim/tb_system.cpp (Verilator full-system harness): --bin --images --nimages --latency --out --tag --max-cycles --cycle-mode --dump-mem --trace
- sw/rocc_driver.h: inline-asm driver with RV32/RV64 pointer checks
- Linker: RAM 0x0000-0x5FFF, stack top 0x5FF0, inputs 0x6000-0x6FFF, outputs 0x7000-0x7FEF, magic 0x7FF0-0x7FFF, cycle start/end 0x7FE4/0x7FE8; output header magic 0x00, status 0x04, mcycle 0x08/0x0C, perf 0x10-0x28, image records at 0x100 stride 0x100

### Phase 6 gate (real measured results, committed at a388b15)
- tools/run_phase6.py --workers 8 ran all 24 jobs; every job bit-exact; logs/phase6_run.log
- Full accelerated 10,000-image runs at latency 1, ALL datasets bit_exact=10000/10000:
  - MNIST: acc 0.8653, cycles/sample 14193.46, DMA 2982/sample, MAC 796/sample, stall 0
  - FMNIST: acc 0.6905, cycles/sample 14193.64, DMA 2982/sample, MAC 796/sample
  - KMNIST: acc 0.6177, cycles/sample 14193.10, DMA 2982/sample, MAC 796/sample
- Weight reuse (resident vs reload) at latency 1, full 10k: resident 14193.x vs reload 21348.x cycles/sample; reload ~50.3% more cycles; DMA words saved per sample ~994 (weights no longer reloaded)
- Speedup sensitivity (latency 1/10/50, 1000-image subset, accel vs scalar, bit-exact both):
  - latency 1: ~7.92x (M/N/K)
  - latency 10: ~7.23x
  - latency 50: ~6.57x
- MACs/cycle end-to-end ~0.895; accelerator MAC state ~0.895; zero stall cycles
- results/phase6/derived.json + summary.csv; per-job JSON + raw .txt in build/eval_runs

### Core regression (committed at dc70020, re-verified)
- verilator --lint-only -Wall rtl/rv32im_core.sv + full top: 0 warnings
- python3 sim/run_core_tests.py: SUMMARY passed=1467 failed=0 (logs/core_reg6.log) — L1/L2/L3/L4/L5/L6 inventory 1467 tests
- Core mutations 11/11 detected (logs/mut_*.log, logs/mutation_results.txt)

## Measurements (every number traces to results/)
- results/phase6/derived.json: full-run cycles/sample, DMA/MAC/stall/other/host overhead per sample, MACs/cycle, DMA words/sample, speedup table (lat 1/10/50), weight-reuse cycle ratio (~1.50x reload/resident)
- results/phase6/*.json: per-job bit_exact count, accuracy hardware vs quantized python vs float, fw/tb cycles, perf breakdown, commands, DMA words
- results/phase4/metrics.json + quant_study.json: float/quant accuracy per dataset, shifts, clip scheme, saturation, logit error vs float, legacy before/after
- results/phase3/coverage_summary.txt: accelerator coverage summary
- cycle_proof firmware: start_cyc/end_cyc/store_span delta >= 100 nops (verified previously)

## Limitations
- PPA: Sky130/OpenLane/OpenROAD/OpenSTA all MISSING -> real area/fmax/power/DRC/LVS/GDSII UNMEASURED; Yosys generic cell/latch/ltp proxy still required (Phase 7 step 1 pending)
- sby/SymbiYosys MISSING -> formal checks skipped (section 8.2 optional)
- riscv32-elf-gcc MISSING; riscv64-elf-gcc with -march=rv32im_zicsr -mabi=ilp32 used for RV32 compile
- torch NOT installed -> numpy-only MLP training (Decision #2)
- No spike/qemu -> host core verified against Python/C IL model, not an architectural reference model
- results/phase4/testdata/*.h (~85M tracked) kept; avoid adding larger generated files

## CI workflow (TASK 1)
- Created `.github/workflows/ci.yml`: `on: push` + `pull_request`, `ubuntu-latest`,
  `timeout-minutes: 15`, installs `verilator g++ make python3 ruff shellcheck` via apt,
  runs `make lint`, `make sim-accel`, then the smoke subset:
  `python3 sim/run_core_tests.py` (core regression 1467 tests) and
  `obj_dir_accel/tb_top_accelerator 424242` (accelerator regression seed 424242,
  171106 tests).
- YAML syntax validated with python3 (`yaml.safe_load` parses cleanly).
- Every workflow command run locally and green:
  - `make lint` RC=0 (== LINT ALL CLEAN ==)
  - `make sim-accel` RC=0
  - `python3 sim/run_core_tests.py` RC=0 (SUMMARY passed=1467 failed=0)
  - `obj_dir_accel/tb_top_accelerator 424242` RC=0 (tests=171106 errors=0 ALL PASS)
- Steps NOT checkable locally (CI-only):
  - `actions/checkout@v4` (GitHub-hosted checkout action)
  - `sudo apt-get install` of verilator/ruff/shellcheck (all tools already present
    locally, versions match: verilator 5.054, ruff 0.17.8, shellcheck present)
- Full `make test` (all 4 accelerator seeds + core) runs in ~3 min locally, well
  under the CI 15-min timeout, so the smoke subset is a strict subset of the local
  run. CI smoke covers: core regression, accelerator build, accelerator seed 424242.
- NOT covered by CI smoke: accelerator seeds 1/12345/999983 (run locally in `make test`),
  `make synth` (Yosys), `make report`/`make audit` (gen_report.py + audit_docs.py),
  firmware build (`make fw`), eval (`make eval`), clean-clone.
- No CI badge added to README yet (badge may be added only after the first green run on GitHub).

## Blockers
(none yet)

## PHASE3_PPA Step 0 — Environment probe (blocked at Step 0, not yet started)
- docker: NOT FOUND (`which docker` -> command not found); cannot run `docker --version`, `docker info` (works without sudo? NO — docker not installed)
- docker pull hpretl/iic-osic-tools: NOT possible (no docker daemon, no sudo to install)
- disk free: /dev/nvme0n1p5 134G avail / 172G total / 19% used (`df -h /home`)
- RAM: 7.1Gi total, 559Mi free, 896Mi available (`free -h`)
- hpretl/iic-osic-tools image pulled: N/A (no docker)
- OpenLane/OpenROAD/OpenSTA/Sky130 image pulled: N/A (no docker)
- Local OpenLane/OpenROAD/OpenSTA: ALL MISSING (per Environment table above)
- Sky130 PDK: NOT FOUND on filesystem
=> Step 0 blocked: Docker unavailable and sudo not permitted. Writing NEEDS_USER.md and stopping at Step 0 per PHASE3_PPA.md hard rule #2.

## TASK 2 — Real waveform (DONE, committed e683391)
- sim/tb_top_accelerator.cpp: trace support added via -DTB_TRACE build flag
  (VerilatedVcdC, gated behind a build flag; checking logic unchanged).
- Makefile: new `make wave` target builds separate obj_dir_accel_trace with
  --trace, records seed 424242 run (CFG, LD_W, LD_A, EXEC, READ) to
  trace_accel.vcd, renders docs/img/waveform.svg via tools/render_wave.py.
- tools/render_wave.py: reads the VCD (no hand-drawn/invented values), labels
  figure with run seed 424242, commit hash, signal-group meanings.
- Verified: `make wave` end-to-end green (tests=171106 errors=0 ALL PASS),
  lint clean, docs/img/waveform.svg (139867 bytes).
- Trace (*.vcd) + obj_dir_accel_trace git-ignored (*.vcd, obj_dir*/).

## TASK 3 — Paper draft refresh (DONE, committed 0eafa1a)
- tools/gen_report.py write_paper(): accuracy per dataset (float/quant/hardware
  from results/phase4/metrics.json + results/phase6/derived.json),
  cycles/sample, per-FSM-state breakdown (mnist_accel_lat1_n10000.json),
  speedup @lat1/10/50 using per-latency scalar baselines (lat1=112390,
  lat10=170350, lat50=427950 -> 10.17x/8.34x/6.90x), test counts (1467 core,
  171106 accel from logs/), mutation counts (11 core, 9 accel from
  logs/mutation_*.txt), coverage, UNMEASURED PPA. Host described as custom
  RV32IM core with RoCC-style port (not Rocket SoC); speedup scope = 1000-image
  subset. [CITATION NEEDED] slots for unverified claims.
- tools/audit_docs.py: new check_paper_numbers() verifying accuracy, speedup
  rows, and test counts against results/logs. Audit passes 0 findings.

## TASK 4 — Scoping notes (DONE, committed 0eafa1a)
- docs/FUTURE_VERIFICATION_SCOPE.md: (a) riscv-arch-test/riscv-tests requirements
  vs rv32im_core.sv implementation with effort estimate + missing features;
  (b) SymbiYosys formal check needs (tools, properties, effort); (c) ranked
  recommendation. Unverified items marked "not verified".

## Mutation checks (all detected, all reverted)
- RTL leaf: mac_pe 272108 errs; mac_array 813400 errs; post_process 137 errs; scratchpad 5665 errs
- Core: 11/11 detected (ALU-ADD, BEQ/BNE/BLT/BGE/BLTU/BGEU inverted, CSR-mcycle, JAL-JALR, LB-to-LW, store-sz)
- Accelerator: 9/9 detected (shift-slot, bias-skip, opcode-any, clear-acc-off, raw-select-off, waddr-ktile-zero, weight-read-off-by-one, capture-one-cycle-late, last-word-skipped)