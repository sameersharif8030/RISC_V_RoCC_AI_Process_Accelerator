# Phase 2 log

## Baseline (pre-Step A, MNIST accel lat=1, per sample)
cycles/sample 14240.72, busy 13427.5.
State table: ex_rd_w 3184.0, ex_cap_w 3184.0, ld_wait 1988.0, ld_run 994.0,
ex_rd_in 796.0, ex_cap_in 796.0, ex_mac_load 796.0, ex_mac_run 796.0,
ex_next 796.0.

## Step A — merge ex_rd_w into ex_cap_w (APPLIED, v2.0)
Pipeline weight reads: issue weight word i+1's address while ST_EX_CAP_W
captures word i; first weight address (col 0) issued during ST_EX_CAP_IN.
Remove ST_EX_RD_W from the datapath (enum/state_idx/PERF_RD selector 14 kept
reserved, value stays 0 for interface stability).

Result (MNIST accel lat=1): cycles/sample 14240.74 -> 11056.74, saving exactly
3184.0 = 4 cycles x 796 ktiles (ex_rd_w -> 0, ex_cap_w -> 3184.0).
Full eval n=10000: 11049.72, bit_exact 10000/10000 on all 3 datasets;
acc 0.9576/0.8561/0.7776 matches v1.3. Directed test added in
sim/tb_top_accelerator.cpp (ex_rd_w==0, ex_cap_w==WPR per ktile).
Final per-state (MNIST lat1): ex_rd_w 0.0, ex_cap_w 3184.0, ex_rd_in 796.0,
ex_cap_in 796.0, ld_run 994.0, ld_wait 1988.0, ex_clear 7.0, ex_pp 35.0,
ex_write 7.0, mac states 796 each, idle 809.22, resp 52.25.

## Step B — DMA overlap with compute (ATTEMPTED, REVERTED, not in v2.0/v2.1)
Reduce ld states (ld_run 994 + ld_wait 1988 = 2982 cycles/sample).
Attempt 1 (ld_reissue_arm): correct but zero gain (2982 unchanged).
Attempt 2 (comb pre-advance in ST_LD_WAIT): broke correctness (23314 errors).
Attempt 3 (cmd_ready during ST_EX_MAC_RUN for LD): incomplete without FSM/TB
rework, reverted to keep tree clean.
Root cause: dma_pending gate blocks same-cycle re-issue; dma_req_ready =
!dma_pending && !dmem_pending, so overlap needs combinational mem_req_valid
driven by mem_resp_valid. Too risky per rules (needs FSM + firmware + TB
co-design). Not pursued further.

## Step C — merge ex_rd_in + ex_cap_in (ATTEMPTED, REVERTED, not in v2.0/v2.1)
Mirror of Step A: issue activation word i+1 while capturing word i.
Result: broken correctness (19246 errors). Root cause: scratchpad is
single-port; between issuing activation address i+1 (in ST_EX_CAP_IN) and
capturing word i, we pass through 4 weight-capture cycles (ST_EX_CAP_W), so
spad_rdata no longer holds act word i when act_word <= spad_rdata runs. Step A
works for weights because weight i+1 is captured right after weight i with no
intervening port use. Reverted; Step A intact.

## Final Phase 2 state
Step A applied (mnist 14240.74 -> 11056.74; fmnist 14240.56 -> 11049.56;
kmnist 14240.60 -> 11049.60). All bit-exact. Steps B and C reverted.
Remaining non-MAC states: ld_wait 1988 (19.4%), ld_run 994 (9.7%),
ex_rd_in 796, ex_cap_in 796.

---

# Phase 2b

## Task 1 — doc derivation (DONE)
tools/gen_report.py: accel_test_count() reads logs/accel_reg.log (written by
`make test`) instead of hand-typed "171080 tests". README.md, STUDY_GUIDE.md,
VERIFICATION_REPORT.md, PAPER_DRAFT.md now derive the count from the log.
PERFORMANCE_REPORT.md per-state table derives from
results/phase6/mnist_accel_lat1_n10000.json (state_cycles_per_sample); "other
cycles/sample" matches cycles.other_accel_per_sample (6458.5) — verified
consistent, not hand-typed.

## Task 2 — audit extension (DONE, proven)
tools/audit_docs.py: added check_logs(), check_accel_test_count_docs(),
check_per_state_table_docs(), check_other_cycles_doc(), check_sweep_csv().
Audit passes 0 findings. Proof: sed README.md to a stale "171080 tests" ->
AUDIT FAILED (1 finding); restore -> AUDIT PASSED. check_sweep_csv verifies
results/phase2/sweep.csv speedup_vs_scalar against derived.json per-latency
baseline (lat1=112390, lat10=170350, lat50=427950 scalar cycles/sample).

## Task 3 — accelerator mutations (DONE, all caught)
sim/run_accel_mutations.py: added weight-read-off-by-one (w_addr_next +1),
capture-one-cycle-late (w_word <= 0), last-word-skipped (ex_wcol == 2'd2).
All 9 accelerator mutations detected (errors > 0, FAIL on identity output);
logs/mut_accel_<name>.log + logs/mutation_accel_results.txt recorded.

## Task 4 — SPAD_DEPTH=512 root cause (DONE)
Root cause: C++ SPAD_DEPTH macro (default 4096) decoupled from Verilator
-GSPAD_DEPTH RTL parameter; testbench ran the full N16K784 layer on an
undersized scratchpad. 512 is unsupported by design (full layer needs ~3136
words; firmware resident layout needs ~3372).
Fix: Makefile couples SPAD_DEPTH (?= 4096) to both -GSPAD_DEPTH and
-DSPAD_DEPTH; docs/SPEC.md documents minimum depth ~3372 / default 4096;
testbench guard #if SPAD_DEPTH >= 4000 unchanged.
Smallest depth passing make test + accel regression: 256 words (128 fails;
scratchpad requires power-of-two >= 2). End-to-end firmware needs >= 4096
(resident layout SPAD_W2=3392).
SPAD_DEPTH=512 verified passing at coupled macro+parameter: tests=172165
errors=0 seed=424242 ALL PASS (recorded in VERIFICATION_REPORT.md).

## Task 5 — Step D design-space sweep (DONE, results/phase2/sweep.csv tracked)
Points: SPAD_DEPTH 256/512/1024/2048/4096 x mem latency 1/10/50, datasets
mnist/fmnist/kmnist. All depths pass sim (bit-exact).
SPAD_DEPTH is storage-only: cycles/sample unchanged at each depth
(lat1 11049.7, lat10 20414.2, lat50 62034.2).
Speedup vs scalar baseline at SAME latency: 10.17x @lat1 (base 112390),
8.34x @lat10 (base 170350), 6.90x @lat50 (base 427950).
Yosys cell/flop: depth256 50008 cells/1135 ffs; depth512 50376/1139;
depth1024 50961/1143; depth2048 52088/1147; depth4096 54208/1151.
Only depth >= ~3372 holds layer-1 weights resident; depths < 3372 force
reload mode (18204 cycles/sample).
Recommendation: SPAD_DEPTH=4096 (default) — smallest power-of-two depth
holding the full layer resident; larger depths add area with no cycles/sample
benefit.

## Step B status
Attempted once (cmd_ready during ST_EX_MAC_RUN for LD); incomplete without
FSM/TB rework, reverted. Previously reverted twice (zero gain / broke
correctness). Not pursued further per rules (keep only if cycles/sample drop
and bit-exact).

---

# Future design note (not code yet) — wide-read / dual-port scratchpad + burst DMA

Motivation: remaining non-MAC states (MNIST lat1) are ld_wait 1988 (19.4%),
ld_run 994 (9.7%), ex_rd_in 796, ex_cap_in 796; MAC states are 796 each.
DMA (2982 cycles/sample = 3 cycles/word) and activation read-capture (796+
796) dominate after Step A removed ex_rd_w.

Proposal A — dual-port scratchpad (separate read ports for activations and
weights): removes the single-port conflict that made Step C (ex_rd_in +
ex_cap_in merge) infeasible. Expected: ex_rd_in 796 -> 0 (issue act word i+1
while capturing word i), saving ~796 cycles/sample. Weight path (Step A) is
already single-consumer per cycle so unchanged.

Proposal B — wide-read scratchpad (e.g. 128-bit = 4 words/cycle read): the
weight capture loop (ex_cap_w, 4 words per ktile x 796 ktiles = 3184
cycles/sample) reads 1 word/cycle. A 4x wide read captures a full weight row
in 1 cycle, reducing ex_cap_w to ~796 cycles/sample, saving ~2388
cycles/sample. Also benefits DMA word fill.

Proposal C — burst DMA (multi-word beats, e.g. 4 words/beat): current DMA
costs 3 cycles/word (issue + 2 wait) = 2982 cycles/sample for 994 words.
Burst beats amortize the per-word issue; steady state ~1 cycle/beat, cutting
ld_run+ld_wait from 2982 to roughly ld_wait-dominated ~994-1490,
saving ~1500-2000 cycles/sample.

Combined estimate (if all three land): ex_rd_in -796, ex_cap_w -2388,
ld states -~1988 => cycles/sample 11049.7 -> ~5877 (~1.88x speedup on top of
Step A), with MAC array (796 MAC cycles/sample) becoming the new bottleneck
at ~796 cycles/sample => hard floor ~796 + control. Requires RTL + firmware +
TB rework; correctness risk high (like reverted Step B/C), so implement only
one at a time with bit-exact gating per Phase 2 rules.

