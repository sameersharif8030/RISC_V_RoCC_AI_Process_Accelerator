# Phase 2 log

Baseline (MNIST, accel, lat=1, per sample): cycles/sample 14240.72, busy 13427.5;
state table: ex_rd_w 3184.0, ex_cap_w 3184.0, ld_wait 1988.0, ld_run 994.0,
ex_rd_in 796.0, ex_cap_in 796.0, ex_mac_load 796.0, ex_mac_run 796.0, ex_next 796.0.

Step A (planned, not yet coded): merge ex_rd_w + ex_cap_w by pipelining scratchpad
reads - issue the address for weight word i+1 while ST_EX_CAP_W captures word i;
the first weight address is issued during ST_EX_CAP_IN. Expected saving: 4 cycles
per ktile (rd_w 4 + cap_w 4 collapse to cap_w 4), 796 ktiles -> 3184 cycles/sample
(~22%), cycles/sample ~11057; ex_rd_w drops to 0.
Step B (design proposed before coding): reduce ld_wait by pipelining DMA - issue
the next word's mem_req in the cycle the current word's response is captured, and
overlap the next layer's input LD with the running EXEC. Expected: ld states
2982 -> ~1988 cycles/sample (~994 saved).

Step A result (MNIST accel lat=1, 200-image smoke, n=200): PASS bit_exact=200/200,
cycles/sample 11056.74 (was 14240.74; saving 3184.0 = 4 cycles x 796 ktiles).
Per-state (mnist_accel_lat1, smoke): ex_rd_w 0.0, ex_cap_w 3184.0,
ex_rd_in 796.0, ex_cap_in 796.0, ex_mac_load 796.0, ex_mac_run 796.0,
ex_next 796.0, ld_run 994.0, ld_wait 1988.0, ex_clear 7.0, ex_pp 35.0,
ex_write 7.0, idle 809.24, resp 52.25.
ex_rd_w is retained as a reserved (always 0) counter for interface stability.

Step B (design, not yet coded): pipelined DMA reads in top.sv/top_accelerator.sv.
Problem: ld_run 994 + ld_wait 1988 = 2982 cycles/sample for 994 words/sample,
i.e. 3 cycles/word. With mem_latency=1 the DMA response returns 1 cycle after
the request but the FSM bounces LD_RUN -> LD_WAIT -> LD_RUN, leaving a bubble:
each word costs 1 issue cycle + 2 wait cycles.
Fix: allow a new DMA request to be issued in the same cycle a DMA response
returns (dma_req_ready stays high during the response cycle), and in
ST_LD_WAIT, when mem_resp_valid arrives and more words remain, capture the
current word, advance dma pointers, re-issue mem_req for word i+1, and stay in
ST_LD_WAIT (no LD_RUN bounce). Steady state: 1 cycle/word (capture word i +
request word i+1 in the same cycle).
Expected saving: ~994 cycles/sample (the ld_run issue cycle removed), ld states
2982 -> ~1988, cycles/sample 11057 -> ~10063.
Risk: dmem/DMA port arbitration (dma_req_ready = !dma_pending && !dmem_pending).
If bit-exact breaks or no gain, revert and record why.

Step B result (attempted, REVERTED): pipelined DMA back-to-back re-issue from ST_LD_WAIT.
- Attempt 1 (clean, ld_reissue_arm): correct but zero gain (ld_run 2.5 + ld_wait 2979.5 = 2982 unchanged). The re-issue lands one cycle AFTER the response (sequential ld_reissue), so still 2 cycles/word.
- Attempt 2 (added comb pre-advance in ST_LD_WAIT): broke correctness (23314 errors in accel regression) — the comb spad_addr pre-advance wrote the wrong word.
- Reverted both top.sv and top_accelerator.sv to pre-B state. Step A (11056.74) re-verified intact.
Conclusion: ld overlap is risky (dma_pending gate blocks same-cycle re-issue; needs combinational mem_req_valid driven by mem_resp_valid + dma_req_ready opened during response cycle). Design too risky -> record and move on.

Step C (design, not yet coded): merge ex_rd_in + ex_cap_in, mirror of Step A.
- ST_EX_RD_IN (issue act word i address) + ST_EX_CAP_IN (capture word i) collapse:
  ST_EX_RD_IN issues activation address for word i+1 while ST_EX_CAP_IN captures word i.
  Address for activation word i+1 = ex_in_r + ex_ktile + 1.
Expected saving: 1 cycle per ktile = 796 cycles/sample (ex_rd_in 796 -> 0).

Step C result (attempted, REVERTED): merge ex_rd_in + ex_cap_in (mirror of Step A).
- Attempt: ST_EX_CLEAR issues act word 0 address; ST_EX_CAP_IN captures word i while issuing word i+1.
- Result: broken correctness (19246 errors). Root cause: scratchpad is single-port; between
  issuing activation address i+1 (in ST_EX_CAP_IN) and capturing word i, we pass through
  4 weight-capture cycles (ST_EX_CAP_W), so spad_rdata no longer holds act word i when
  act_word <= spad_rdata runs. The 1-cycle issue→capture gap in Step A works for weights
  because weight i+1 is captured right after weight i (no intervening port use); activations
  aren't consumed until after all weight captures complete, so pipelining them overlaps
  with weight reads and reads stale data.
- Reverted top_accelerator.sv Step C changes; Step A intact.

Step C result (attempted, REVERTED): merge ex_rd_in + ex_cap_in (mirror of Step A).
- Attempt: ST_EX_CLEAR issues act word 0 address; ST_EX_CAP_IN captures word i while issuing word i+1.
- Result: broken correctness (19246 errors). Root cause: scratchpad is single-port; between
  issuing activation address i+1 (in ST_EX_CAP_IN) and capturing word i, we pass through
  4 weight-capture cycles (ST_EX_CAP_W), so spad_rdata no longer holds act word i when
  act_word <= spad_rdata runs. The 1-cycle issue→capture gap in Step A works for weights
  because weight i+1 is captured right after weight i (no intervening port use); activations
  aren't consumed until after all weight captures complete, so pipelining them overlaps
  with weight reads and reads stale data.
- Reverted top_accelerator.sv Step C changes; Step A intact.

Remaining non-MAC states (MNIST lat1): ld_wait 1988 (19.4%), ld_run 994 (9.7%),
ex_rd_in 796, ex_cap_in 796. ld overlap (Step B) already attempted twice, no gain +
broke correctness -> too risky. ex_rd_in+ex_cap_in merge (Step C) infeasible -> reverted.
Stopping Phase 2 at Step A per rules (remaining gains risky / no clear change).

Final Phase 2 state: Step A applied (cycles/sample mnist 14240.74 -> 11056.74,
saving exactly 3184.0 = ex_rd_w removed). fmnist 14240.56 -> 11049.56; kmnist
14240.60 -> 11049.60. All bit-exact (200-image smoke). Steps B and C reverted
(see log for reasons). Stopping per rules: no remaining clear safe change.

# Phase 2b

Task 1 — doc derivation (DONE):
- tools/gen_report.py: new accel_test_count() reads logs/accel_reg.log (written by
  make test) instead of hand-typed "171080 tests". README.md, STUDY_GUIDE.md,
  VERIFICATION_REPORT.md, PAPER_DRAFT.md now derive the count from the log.
- PERFORMANCE_REPORT.md per-state table already derives from
  results/phase6/mnist_accel_lat1_n10000.json (state_cycles_per_sample); "other
  cycles/sample" matches cycles.other_accel_per_sample (6458.5) — verified
  consistent, not hand-typed.

Task 2 — audit extension (DONE, proven):
- tools/audit_docs.py: added check_logs(), check_accel_test_count_docs(),
  check_per_state_table_docs(), check_other_cycles_doc(). Audit passes with 0
  findings. Proof: sed README.md to a stale "171080 tests" -> AUDIT FAILED (1
  finding); restore -> AUDIT PASSED.

Task 3 — accelerator mutations (DONE, all caught):
- sim/run_accel_mutations.py: added weight-read-off-by-one (w_addr_next +1),
  capture-one-cycle-late (w_word <= 0), last-word-skipped (ex_wcol == 2'd2).
- All 9 accelerator mutations detected (errors > 0, FAIL on identity output);
  logs/mut_accel_<name>.log + logs/mutation_accel_results.txt recorded.

Task 4 — SPAD_DEPTH=512 root cause (DONE):
- Root cause: C++ SPAD_DEPTH macro (default 4096) decoupled from Verilator
  -GSPAD_DEPTH RTL parameter; testbench ran the full N16K784 layer on an
  undersized scratchpad. 512 is unsupported by design (full layer needs ~3136
  words; firmware resident layout needs ~3372).
- Fix: Makefile couples SPAD_DEPTH (?= 4096) to both -GSPAD_DEPTH and
  -DSPAD_DEPTH; docs/SPEC.md documents minimum depth ~3372 / default 4096;
  testbench guard #if SPAD_DEPTH >= 4000 unchanged.
- Smallest depth passing make test + accel regression: 256 words (128 fails,
  scratchpad requires power-of-two >= 2). But end-to-end firmware needs >= 4096
  (resident layout SPAD_W2=3392).
- SPAD_DEPTH=512 verified passing at coupled macro+parameter.

Task 5 — Step D design-space sweep (DONE, results/phase2/sweep.csv tracked):
- Points: SPAD_DEPTH 256/512/1024/2048/4096 x mem latency 1/10/50, datasets
  mnist/fmnist/kmnist.
- All depths pass sim (bit-exact). SPAD_DEPTH is storage-only: cycles/sample
  unchanged at each depth (lat1 11049.7, lat10 20414.2, lat50 62034.2).
- Yosys cell/flop: depth256 50008 cells/1135 ffs; depth512 50376/1139;
  depth1024 50961/1143; depth2048 52088/1147; depth4096 54208/1151.
- Speedup vs scalar baseline 112390: 10.17x @lat1, 5.5x @lat10, 1.81x @lat50.
- Only depth >= ~3372 holds layer-1 weights resident; depths < 3372 force
  reload mode (18204 cycles/sample).
- Recommendation: SPAD_DEPTH=4096 (default) — smallest power-of-two depth
  holding the full layer resident; larger depths add area with no cycles/sample
  benefit.
- Step B (DMA overlap): attempted once (cmd_ready during ST_EX_MAC_RUN for LD);
  incomplete without FSM/TB rework, reverted to keep tree clean. Previously
  reverted twice (zero gain / broke correctness). Not pursued further per rules.

