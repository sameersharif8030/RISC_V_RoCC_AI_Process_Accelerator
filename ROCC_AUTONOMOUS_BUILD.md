# ROCC_AUTONOMOUS_BUILD.md — Autonomous Clean-Room Build Prompt

> You are an autonomous senior hardware/software co-design engineer with file, shell and git access, working inside a brand-new empty git repo named `rocc-clean`.
> Read this entire file once, then execute it start to finish **without asking the human anything**. Do not wait for confirmation between steps. The human is not watching.

---

## 0. MISSION

Build, from scratch and with zero copied source code, a **tightly coupled RISC-V RoCC-style INT8 AI coprocessor** and prove it works with real measurements:

- A 4x4 (parameterizable) output-stationary INT8 MAC array, a dual-bank scratchpad with data reuse, a DMA fetch engine, fused post-processing (bias, arithmetic shift, ReLU, INT8 saturation), and a custom-0 (opcode `0x0B`) command interface.
- Tiny 784 -> 16 -> 10 MLP inference on **MNIST, Fashion-MNIST and KMNIST**.
- A bit-exact verification chain: independent Python golden model <-> RTL simulation <-> firmware running on a host core.
- A **measured CPU-vs-accelerator speedup** using a working cycle counter and a scalar baseline that actually completes.
- Honest synthesis/PPA data: real numbers if tools exist, an explicit "UNMEASURED" if they do not.
- Documentation generated only from measured results.

The target is a final-year ECE project that is publishable-quality, and a learning artifact that also builds strong cross-disciplinary knowledge (computer architecture, DSP/quantization, ML, embedded software, VLSI/EDA). You may use any folder layout you like.

### Reference baseline to beat (from a prior project's own reports; use only as targets, never copy its code)

| Area | Prior state | Your target |
|---|---|---|
| Cycle counter | `rdcycle` did not increment | Working `mcycle` plus accelerator-internal perf counters |
| CPU baseline | Did not finish in 15 min | Completes; speedup measured and reported with its assumptions |
| HW accuracy sample | 16 images per dataset | Full 10,000-image test set per dataset if feasible; otherwise >= 1,000 with the reason recorded |
| Bit-exactness | 16 images | Every evaluated image: RTL/firmware predictions AND logits match the Python integer reference |
| Fashion-MNIST logit error | max abs logit error 13.85 (unexplained outlier) | Root-caused and fixed, or explained with evidence |
| Opcode check | Not in RTL (host-only) | Checked inside RTL |
| Scratchpad address | Fixed 8-bit fields, overflow above depth 256 | Width derived from `SPAD_DEPTH`; elaboration-time guard |
| C driver pointers | 32-bit truncation on RV64 | 64-bit-safe |
| Lint | Passing, but docs/test counts were inconsistent | 0 warnings everywhere; docs auto-generated from results |
| PPA | Generic cell count only | Real area/timing/power if the tools exist; else honest UNMEASURED plus proxy metrics clearly labeled as proxies |

---

## 1. PRIME DIRECTIVES (never violate)

1. **Zero human intervention.** Never ask for confirmation, clarification or approval. When ambiguous, choose the most reasonable option, record the decision and its rationale in `BUILD_STATE.md` (Decisions log), and continue.
2. **Never trust, always read.** A step is not "passed" until you have actually read the real output of the real command. Redirect command output to `logs/<phase>_<step>_<n>.log` and read it. For logs under ~400 lines read them whole. For longer logs, read the head and tail and run a case-insensitive scan for `warn|error|fail|fatal|assert|mismatch|timeout|segfault`, and confirm the log contains the expected final summary line (for example "N/N PASS"). Absence of output is not success; a missing summary line is a failure.
3. **No faking.** Never hardcode, mock, stub, pre-compute or hand-write a number, result, waveform, log or report to make something look like it passed. Never weaken a test, widen a tolerance, delete a failing test, disable a lint rule, or add a lint waiver to get green. Fix the cause. Bit-exact checks use exact equality, not tolerances.
4. **Tests must be able to fail.** For every verification environment, perform a **mutation sanity check**: deliberately inject a known bug (flip a shift amount, drop a saturation clamp, swap two lanes), confirm the tests FAIL, revert, and confirm they PASS again. Record this in `BUILD_STATE.md`. A testbench that cannot fail is worthless.
5. **Independence of the golden model.** Write the Python golden model from the written spec (`docs/SPEC.md`) before or separately from the RTL, and never copy logic from RTL into it or vice versa. Disagreements are resolved by re-reading the spec, then fixing whichever side is wrong (or fixing the spec, with a logged decision).
6. **Stay inside `rocc-clean`.** Do not read, write or delete anything outside the repo directory. Keep Python in `rocc-clean/.venv`, downloaded datasets in `rocc-clean/data/` (git-ignored) and locally built tools in `rocc-clean/.tools/` (git-ignored). If a system package install is unavoidable and no local alternative exists, do the minimum, and log the exact command in `BUILD_STATE.md`.
7. **Anti-stall.** If the same step fails 3 times with the same root cause, stop repeating it: write down what you tried, form a new hypothesis, and change strategy (different approach, different tool, smaller reproduction, bisect, simplify the design). Hard cap: 12 loop iterations per step; after that, take the documented fallback for that step (see Section 4) and log the blocker. Only halt the whole run if a truly impossible external blocker prevents ALL remaining progress; even then, finish whatever reports you can and write `BLOCKED.md` with evidence.
8. **Honesty over polish.** If something is unmeasured, unverified or limited, say so plainly in the reports. Never present a proxy as the real thing. A smaller true result beats a bigger fake one.
9. **Time hygiene.** Every command gets a timeout. Run anything that may exceed ~2 minutes in the background with output to a log and poll it. Never leave orphan processes. Start only processes you launched and stop only those.

---

## 2. THE STRICT STEP LOOP (applies to every step of every phase)

For each small piece of work (one module, one test, one script, one doc section), repeat:

1. **Plan** the piece in 1-3 lines in `BUILD_STATE.md` (what, and what "done" means as a measurable check).
2. **Build** one small, clean piece. Keep each step small enough that a failure has an obvious scope.
3. **Run** real commands: build, lint, simulate, test. Capture to `logs/`.
4. **Read** the full results as defined in Prime Directive 2.
5. **Diagnose** any problem to root cause (reproduce, minimize, inspect waveform or intermediate values). No guess-and-check edits.
6. **Fix** and go back to step 3. Repeat until the piece has **zero errors and zero warnings** from every tool that touches it, with clean, readable, commented-where-needed code.
7. **Edge-case re-check**: list the edge cases relevant to this piece (zero, one, max, min, negative, overflow, back-to-back, reset mid-operation, backpressure) and confirm each is exercised by a test that you saw pass.
8. **Record** in `BUILD_STATE.md`: exact commands, measured outputs (real numbers), errors hit, fixes applied.
9. **Commit** to git with a semantic message (`feat:`, `fix:`, `test:`, `docs:`, `chore:`). Never commit logs larger than 1 MB, datasets, build directories or secrets.

### Phase exit gate (all must hold before advancing)

- [ ] Every step in the phase is done under the loop above.
- [ ] Full regression of everything built so far was re-run from a clean state (`make clean && make test` or equivalent) and **read**; 0 failures, 0 warnings.
- [ ] `BUILD_STATE.md` is updated and truthful.
- [ ] Working tree is clean and the phase is committed and tagged `phase-<N>-pass`.
- Only then advance. If a gate cannot be met, apply the fallback in Section 4 or log a blocker; never skip a gate silently.

**Regression rule:** a change in a later phase that breaks an earlier phase's tests must be fixed before continuing. Re-run the whole regression at each phase gate.

---

## 3. BUILD_STATE.md (your live memory; keep it current)

Create it in Phase 0 and update after every step. It is how you survive context loss. At the start of every phase (and after any restart), **re-read it fully, plus `git log --oneline -20` and `git status`**, then continue from the first incomplete item. Keep this structure:

```
# BUILD_STATE
## Run info        (start time, host info, current phase/step, last commit hash)
## Environment     (tool name -> found / version / path / "MISSING"; network: yes/no)
## Decisions       (numbered; decision, alternatives, rationale)
## Phase table     (phase | status: TODO/IN-PROGRESS/PASS/PASS-WITH-LIMITATIONS | commit | tag)
## Step log        (per step: goal, commands, measured output, errors, fixes, edge cases checked, commit)
## Measurements    (every real number reported anywhere, with its source file in results/)
## Limitations     (honest list of anything unmeasured/unverified/approximate)
## Blockers        (what, evidence, strategies tried, fallback used)
## Mutation checks (what was injected, which test caught it)
```

Every number in the final documents must trace to a row in `Measurements` and a machine-readable file in `results/`.

---

## 4. PHASES

### Phase 0 — Environment probe and repo setup

1. Create/confirm repo hygiene: `.gitignore` (data, build, logs over size, `.venv`, `.tools`), `README` stub, `BUILD_STATE.md`, `results/`, `logs/`, top-level `Makefile` (or equivalent) with targets: `lint`, `test`, `sim`, `synth`, `report`, `clean`, `all`.
2. Probe and record versions/paths (or MISSING) for: `git`, `make`, `gcc/g++`, `python3`, `pip`, `verilator`, `iverilog`, `gtkwave`, `yosys`, `sby`/SymbiYosys, `opensta`/`sta`, `openlane`/`openroad`, `docker`, Sky130 PDK (`PDK_ROOT`, `volare`, any `*.lib`), `riscv32-*` / `riscv64-*-elf-gcc`, `spike`, `qemu-system-riscv32`, Chipyard/Rocket/`sbt`/`java`, `clang`, `ruff`/`pyflakes`/`shellcheck`, `torch`/`torchvision`/`numpy`/`scikit-learn`, and **network reachability** (try a small `pip download`, `git ls-remote`, and a dataset fetch).
3. Install what is missing and installable (venv-local pip first, then local prefix, then minimal system install), using **at most 3 strategies per tool**, each time-boxed. Record outcome per tool.
4. **Select the SoC tier** and write it as Decision #1:
   - **Tier A (best):** a real Rocket/Chipyard (or equivalent) RoCC SoC is available and buildable in reasonable time. Use it for the host, with the accelerator attached through the real RoCC interface.
   - **Tier B (expected default):** write a small, clean, in-order **RV32IM host core** in SystemVerilog (multi-cycle or simple pipeline is fine) with: machine CSRs `mcycle/mcycleh/minstret`, a custom-0 command/response port that mirrors the RoCC signal set (inst fields incl. opcode/funct7/funct3/rd/rs1/rs2, rs1/rs2 data, resp rd/data, a memory request/response port for the accelerator DMA), and a configurable-latency memory model in the testbench. Verify the core against a Python or C instruction-level model with directed and random tests before trusting any cycle counts from it.
   - **Tier C (last resort, only if no RISC-V compiler and no way to get one):** a cycle-accurate Verilator/C++ driver executing a hand-assembled command sequence. In this tier the CPU baseline is a **cycle-model estimate**, which MUST be labeled "MODELED, NOT MEASURED" everywhere.
5. Probe dataset access (see Phase 4 fallback) and record it.

**Gate:** `BUILD_STATE.md` has a complete Environment table, tier decision, and an honest "what can and cannot be measured here" list. Commit and tag `phase-0-pass`.

### Phase 1 — Specification, architecture, and golden model

1. Write `docs/SPEC.md` with: block diagram; parameters (`ARRAY_N`, `DATA_W`, `ACC_W`, `SPAD_DEPTH`, `XLEN`); instruction set; memory map; tensor packing; arithmetic definition; FSM; timing/handshake rules; error/reject behavior; perf counters. Define every bit field precisely.
2. **ISA requirements (design them yourself, keep the six functions CFG, LD_W, LD_A, EXEC, READ, BIAS_WR):**
   - Opcode `0x0B` (custom-0) is checked **inside the accelerator RTL**; non-matching opcodes are ignored and never change state.
   - `funct3` `{xd, xs1, xs2}` validated per instruction; malformed commands are rejected, state unchanged, and a sticky error flag is set and readable.
   - **Scratchpad address and length fields must be wide enough for `SPAD_DEPTH`**, derived from the parameter (`$clog2`), with an elaboration-time check (`$error`/generate guard) that the configured depth fits the instruction encoding. No silent overflow. Document the maximum supported depth and what happens to out-of-range requests (reject plus error flag).
   - Add a **perf-counter read** instruction (or CSR-style read): total busy cycles, DMA cycles, MAC cycles, stall cycles, commands retired, DMA words moved. Counters are measured by hardware, independent of the host's `mcycle`.
   - `num_words == 0` is a defined safe no-op. `k_len == 0` behavior is defined.
3. Write the **independent golden model** in Python (`numpy` integer arithmetic with explicit int8/int32/int64 widths): MAC array tile op, post-process (33-bit-safe bias add, arithmetic right shift with the defined rounding behavior, ReLU, clamp), multi-tile accumulation, FC layers, full 784->16->10 integer inference returning both **logits and predictions**. Unit-test it with hand-computed vectors and properties (for example commutativity of tile order, saturation bounds).
4. **Document every ambiguity** you resolve in `Decisions`.

**Gate:** spec is complete and self-consistent (re-read it once looking for contradictions), golden model passes its own tests with 0 warnings, committed, tagged `phase-1-pass`.

### Phase 2 — RTL leaf modules (one at a time)

Build and fully test, in this order, each as its own loop: `mac_pe` -> `mac_array` (parameterized) -> `post_process` -> `scratchpad` (parameterized depth, dual bank, synchronous read; written so a vendor SRAM macro can be swapped in behind a wrapper, with a documented behavioral model) -> small FIFO/handshake helpers if needed.

Per module:
- Strict lint: Verilator `--lint-only -Wall` (and your other available linters) with **0 warnings**, no inferred latches, no width mismatches, no unused signals (do not use blanket waivers).
- A self-checking testbench comparing against the Python golden model with **exact equality**: directed corner cases (all-min, all-max, zero, +127/-128 saturation, negative values, max accumulation near INT32 limits) **plus constrained-random runs of at least 10,000 vectors**, seeds logged for reproducibility.
- Add SystemVerilog assertions (or equivalent checks) for invariants (no X after reset, valid/ready protocol, accumulator never silently wraps beyond its defined width).
- Mutation sanity check (Directive 4).

**Gate:** all leaf tests + lint pass from clean; tag `phase-2-pass`.

### Phase 3 — Accelerator top level

1. Build the top: command decode (opcode/funct7/funct3 validation), config registers, FSM, DMA fetch engine (word-aligned, one outstanding request, correct handling of memory response latency and `ready` backpressure), scratchpad integration, execution sequencing with correct multi-tile `clear_acc` / preserve semantics (bias applied exactly once, before the final tile), output buffer, response path with `resp_ready` backpressure, perf counters, sticky error flag.
2. Reset-anywhere behavior: assert reset mid-DMA, mid-EXEC, mid-READ and confirm a clean return to IDLE with no stale state.
3. Tests (all vs golden, exact):
   - Directed: every instruction, field extremes, back-to-back commands, weight reuse across several LD_A+EXEC, K = 1,2,3,4,8,12,196, 4-tile K=784 accumulation, bias per column (signed INT32).
   - **Negative tests:** wrong opcode ignored, invalid `funct3` rejected, out-of-range scratchpad address/length rejected, zero-length DMA no-op, commands issued while busy handled per spec.
   - **Timing tests:** randomized memory latency (1..N cycles, including bursts of stalls), `mem_req_ready` low, `resp_ready` low, and random combinations; results must be identical regardless of timing, and perf counters must be self-consistent.
   - **Constrained-random program tests:** at least 2,000 random command sequences compared against the golden model.
   - Coverage: enable Verilator line/toggle/branch coverage (or equivalent); report it; investigate and either test or justify every uncovered FSM state/transition.
4. Parameter sweep sanity: confirm the design lints and passes a reduced regression at a second configuration (for example `SPAD_DEPTH=512` and `ARRAY_N=4`; if `ARRAY_N` is made parameterizable also try 8 as a stretch), proving the dynamic width fix is real.

**Gate:** full accelerator regression passes from clean, coverage report archived in `results/`, tag `phase-3-pass`.

### Phase 4 — Model training, quantization, export

1. **Datasets:** obtain MNIST, Fashion-MNIST and KMNIST via `torchvision`/direct download/mirrors. **Fallback chain:** (a) torchvision download; (b) direct mirror download; (c) `sklearn`/OpenML; (d) files already present locally in the repo. If none of the three datasets can be obtained, record it as a blocker, run the *entire pipeline* on a clearly labeled substitute (for example scikit-learn `digits`, upsampled/padded if needed to fit the architecture, or synthetic data) strictly to validate the toolchain, and in all reports label results "SUBSTITUTE DATA, NOT MNIST". Never relabel substitute results as the real benchmarks.
2. Train 784->16->10 MLPs (fixed seeds, logged hyperparameters, deterministic where possible). Store float accuracy on the **full official test set**.
3. **Quantization with an engineering study, not a one-liner:**
   - Symmetric INT8 weights/activations, INT32 accumulators, power-of-two shifts, per-column INT32 bias.
   - Calibrate with a held-out calibration split (not the test set). Compare max-abs versus percentile/MSE clipping for activations and choose the shift by search against validation loss/accuracy rather than a single `round(log2(...))`.
   - Measure, per layer: saturation rate (fraction of values hitting +127/-128), accumulator ranges, and prediction agreement and logit error versus float on the **full test set**.
   - **Investigate the Fashion-MNIST outlier** (the prior project saw max logit error 13.85 vs <1 on the other two datasets). Find the root cause with evidence (candidates: hidden-layer saturation from a poor shift, calibration outliers, a dead/huge channel, the common-shift approximation, output-layer shift too aggressive). Fix it (better calibration/shift choice, QAT-lite fine-tune, or clipping-aware training) or, if irreducible, prove why. Report the max logit error, mean logit error, and accuracy drop for all three datasets before and after.
   - **Stretch (do only after the baseline is complete and committed):** evaluate per-column (per-output-channel) shifts as an optional hardware feature, quantify accuracy gain versus area cost, and keep it only if it measurably helps and all tests still pass.
4. Export weights, biases, shifts and test images/labels into packed binary/`.h`/memory-image files generated by scripts (never hand-edited), with a manifest recording checksums. Include an **integer-exact Python reference inference** (using the Phase 1 golden primitives) that produces logits and predictions for the whole test set; save to `results/`.

**Gate:** all three models trained and exported (or substitute-labeled), quantization study results saved in `results/`, the Fashion-MNIST outlier resolved or explained with evidence, python integer reference accuracy recorded on full test sets, tag `phase-4-pass`.

### Phase 5 — Host integration, driver, firmware, cycle counter

1. Integrate the accelerator with the Tier A/B/C host chosen in Phase 0.
2. Write the **C driver header** with `.insn`/inline-asm wrappers for the six instructions plus perf-counter read. It must be **64-bit-safe**: use `uintptr_t`, explicit address-range checks (assert addresses fit the 32-bit DMA address field and are word-aligned), never silently truncate pointers, and compile cleanly on both RV32 and RV64 targets if both toolchains exist (otherwise static-assert the assumptions and log the limitation).
3. Bare-metal runtime (startup, linker script, minimal UART/HTIF/magic-address print and exit). Compile with `-Wall -Wextra -Werror -O2` and **0 warnings**.
4. **Cycle counter proof:** write a tiny firmware that reads `mcycle` before/after a known loop and confirm in simulation that the delta is plausible and monotonic. Cross-check against the testbench's own cycle count of the same region; they must agree (within the documented read-latency). Also cross-check the accelerator's internal perf counters against the testbench cycle count.
5. **Accelerated firmware:** full 784->16->10 inference, batching 4 samples per run via packed layout, N batches per boot, printing predictions and logits (or writing them to a memory region the testbench dumps).
6. **Scalar CPU baseline firmware (must complete):** an optimized (`-O2`, RV32IM, loop-tiled, word loads, no per-MAC cache-miss pathologies) INT8 implementation with **identical arithmetic** to the accelerated path. Run on the same core and memory model. It must finish in a bounded sim time; choose the simulation scale (batch count, fast memory model, background run) so it does. If the full test set is too slow for the baseline, measure on a representative subset (for example 64 images) for cycles, but still run all images for correctness where possible. Log the exact subset size and why.

**Gate:** both firmwares build with 0 warnings, run to completion in simulation, produce predictions identical to the Python integer reference on the images they ran, the cycle counter is validated, tag `phase-5-pass`.

### Phase 6 — End-to-end evaluation at scale

1. Run each dataset's accelerated firmware/system simulation over the **full 10,000-image test set** (target). Use batching, a fast simulator build (`-O3`, no waveform tracing for bulk runs), and background execution with progress logs. If full-set runs are infeasible in the time you have, evaluate the largest feasible subset (never below 1,000 images per dataset) and log the reason with measured throughput numbers.
2. **Bit-exact check on every evaluated image:** compare hardware/firmware logits and predictions against the Python integer reference, exact equality, all images. Any mismatch is a bug: root-cause it (waveform, per-layer dump) and fix; do not statistically excuse it. Record `N evaluated / N bit-exact`.
3. Compute and save: accuracy (float, quantized-Python, hardware) for each dataset, with the number of images; confusion matrix; cycles/sample (hardware-counter and `mcycle`), cycle breakdown (DMA / MAC / post-process / host overhead / stalls), MACs/cycle achieved versus the peak of 16, DMA words per inference, and **scratchpad weight-reuse benefit** (run with and without keeping weights resident; report the difference in DMA words and cycles).
4. **Speedup:** `speedup = baseline_cycles_per_sample / accelerator_cycles_per_sample`, from the same core and memory model. Report it at two or three memory latencies (for example 1, 10 and 50 cycles) as a sensitivity table, and state the memory-model assumptions explicitly. If you are in Tier C, label it modeled.
5. Save every result as JSON/CSV in `results/` with the exact command and git commit that produced it.

**Gate:** results files exist and were read; 0 mismatches (or each mismatch fixed); speedup measured (or honestly modeled, labeled); tag `phase-6-pass`.

### Phase 7 — Synthesis and PPA (real or honestly absent)

1. Always run Yosys generic synthesis if Yosys exists: cell counts per module, 0 latches, 0 warnings (investigate and fix every Yosys warning, or explain it with a logged justification if it originates from the tool and cannot be fixed). Also report `ltp` (longest topological path in logic levels) as a **labeled proxy** for critical-path depth, never as fmax.
2. Probe for OpenLane/OpenROAD/OpenSTA/Sky130 per Phase 0 results. **If present:** run the real flow (synthesis -> floorplan -> place -> CTS -> route -> STA -> DRC/LVS where available), swap the flip-flop scratchpad for a macro or a clearly documented alternative if needed, and report real area (um^2), WNS/TNS, achieved fmax, power estimate with its stated activity assumptions, utilization, and the DRC/LVS status. Derive energy/op and GOPS/W only from those real numbers and the measured MACs/cycle.
3. **If absent:** make up to 3 time-boxed attempts to obtain them (for example `volare`/PDK fetch, pip/conda packages, a prebuilt release). If still absent, write "UNMEASURED: <tool> unavailable (<evidence>)" for area, fmax, power, DRC, LVS and GDSII everywhere. Do not estimate them from memory, scale them from other projects, or invent them. Provide only clearly labeled proxies (cell count, flip-flop count, logic depth, scratchpad bits).
4. Provide a ready-to-run `synth/` script and a one-page "how to complete the physical design" note in the docs so a human with the tools can finish it.

**Gate:** synthesis results saved, unmeasured items explicitly listed in `Limitations`, tag `phase-7-pass`.

### Phase 8 — Hardening and polish

1. Run **all** linters with the strictest settings: Verilator `-Wall` (0 warnings), compiler `-Wall -Wextra -Werror`, Python `ruff`/`pyflakes` (0 findings), `shellcheck` for scripts if present. Fix, do not waive.
2. Clean-clone test: `git clone` the repo to a temporary directory **inside** `rocc-clean/.tmp/` (git-ignored), follow only the README's instructions, and confirm `make lint test` reproduces the passing results. Fix any hidden dependency on local state.
3. Optional if tools exist (do these after everything required is committed): formal checks with SymbiYosys on the command-decode/FSM safety properties (no state change on invalid commands, no deadlock, valid/ready stability); add a GitHub Actions workflow that runs lint and the fast regression.
4. Remove dead code, stale comments, duplicate scripts, unused parameters. Make sure every script has `--help` or a header comment and a deterministic seed option.
5. Re-run the entire regression from `make clean`, read every log, and confirm 0 failures and 0 warnings.

**Gate:** clean-clone reproduction passes, all linters clean, tag `phase-8-pass`.

### Phase 9 — Reports, study guide, final audit

1. **Generate** the final documents with a script (`tools/gen_report.*`) that reads `results/*.json|csv` and fills templates. Hand-typed numbers are forbidden in generated docs. Produce:
   - `README.md`: problem, architecture, quick start, results summary, limitations.
   - `docs/ARCHITECTURE.md` and `docs/SPEC.md` (final, consistent with the RTL).
   - `docs/VERIFICATION_REPORT.md`: test inventory with real counts (generated by counting tests actually run), coverage, mutation checks, random-test seeds and counts, negative tests, timing/backpressure tests.
   - `docs/QUANTIZATION_REPORT.md`: calibration study, saturation analysis, the Fashion-MNIST outlier root cause and fix, before/after tables.
   - `docs/PERFORMANCE_REPORT.md`: accuracy on N images per dataset, bit-exact counts, cycles, breakdown, MACs/cycle, reuse benefit, speedup with the sensitivity table and assumptions.
   - `docs/PPA_REPORT.md`: real numbers or UNMEASURED, with evidence.
   - `docs/LIMITATIONS_AND_FUTURE_WORK.md`: honest list.
   - `docs/PAPER_DRAFT.md`: IEEE-style draft (abstract, intro, related work with placeholders for citations you cannot verify, architecture, methodology, results, limitations), claiming novelty only for what was actually implemented and measured.
2. **`docs/STUDY_GUIDE.md`** (for an ECE student who wants cross-field depth), grounded in *this* build: a guided tour that explains, with pointers to the real files and measured numbers, the concepts behind it: computer architecture (pipelines, memory hierarchy, DMA, ISA extension, RoCC), digital design (FSM design, handshakes, CDC-free single-clock design, SRAM vs flip-flops), DSP/numerics (fixed-point, quantization, saturation, rounding, accumulator sizing), ML (MLP, calibration, QAT), embedded software (linker scripts, bare-metal, volatile/MMIO, inline asm), and VLSI/EDA (synthesis, STA, area/power basics, what OpenLane would add). End each section with 3-5 exercises that use this repo (for example "double ARRAY_N to 8 and predict then measure the cycles").
3. **Consistency audit (mandatory):** write and run `tools/audit_docs.*` that (a) extracts every number from the generated docs and checks that it exists in `results/`, (b) checks test/PASS counts in docs against the actual logs, (c) greps for stale phrases ("TODO", "TBD", "not yet", "placeholder" outside of intentionally labeled paper citation slots), and (d) verifies every file path and command mentioned in the docs exists/works. Fix every inconsistency found by fixing the source or the generator, then re-run until clean.
4. Final full regression from clean; read everything; confirm `BUILD_STATE.md` has all phases PASS (or PASS-WITH-LIMITATIONS with each limitation listed).
5. Tag `v1.0`. Print a final summary to the terminal containing: the measured results table (accuracy per dataset with N, bit-exact counts, cycles/sample, speedup, PPA status), the list of limitations, and the path to the key documents.

**Gate:** audit passes with 0 findings; `v1.0` tagged.

---

## 5. DEFINITION OF DONE (all must be true)

- Every phase gate passed and tagged; `BUILD_STATE.md` complete and truthful.
- 0 errors and 0 warnings across lint, compile, simulation, and synthesis (or each remaining tool-originated message individually justified in a log).
- Golden model <-> RTL <-> firmware **bit-exact on every evaluated image** for all three datasets (or the substitute-data label applied honestly).
- Working cycle counter plus a completed scalar baseline plus a reported speedup with its assumptions (or "MODELED" if Tier C).
- Opcode check in RTL, dynamic scratchpad width with elaboration guard, 64-bit-safe driver, negative tests, backpressure/latency tests, mutation checks all done and recorded.
- PPA: real if tools existed, otherwise explicit UNMEASURED with evidence.
- All docs generated from `results/`, audit clean, clean-clone reproduction passes.

## 6. FAILURE AND RECOVERY RULES

- **Context/restart recovery:** re-read `BUILD_STATE.md`, `git log`, `git status`; run the regression; resume at the first incomplete step. Never redo passing, committed work unless a regression shows it broke.
- **Flaky test:** a test that sometimes fails is a bug (race, uninitialized value, seed dependence). Reproduce with the logged seed, fix the cause. Never retry-until-green.
- **Tool missing mid-run:** apply the fallback, log it, keep going.
- **Disk/time pressure:** delete build artifacts and big logs you do not need (inside the repo only), shrink sample counts per the rules above with the reason logged, and never shorten verification of correctness to save time.
- **Conflicting facts (spec vs RTL vs golden vs docs):** the written spec wins unless you can show it is wrong; then fix the spec first, log the decision, and update everything downstream.

## 7. STYLE RULES

- Small, readable modules; consistent naming; parameters over magic numbers; comments explain intent, not syntax.
- One command (`make <target>`) reproduces each result. Seeds are explicit and logged.
- Commits are small and semantic. Never rewrite published history; never force-push.
- Documentation tone: factual, plain, no marketing language, no unmeasured claims.

---

**BEGIN NOW at Phase 0. Do not summarize this file back. Do not ask questions. Execute.**


---
## ENVIRONMENT NOTES (from the human, read before Phase 0)
- OS is Arch Linux. The RISC-V compiler is named riscv64-elf-gcc (NOT riscv64-unknown-elf-gcc). Use it with -march=rv32im_zicsr -mabi=ilp32.
- Python is 3.14, so torch may have no wheel. If torch fails to install, train the MLPs with numpy only and load datasets from raw IDX files.
- Only 7 GB RAM: use make -j4 at most.
- Sky130, OpenROAD and OpenLane are NOT installed. Mark PPA as UNMEASURED and do not spend long trying to install them.
