# Performance Report

Measured from results/phase6/derived.json (full 10,000-image runs, latency 1,
weight-resident unless noted).

## Full-run table

| MNIST | 10000 | 0.9571 | 0.9576 | 12 | 6 | maxabs | 0.0000 | 0.0000 | 0.9892 |
| FMNIST | 10000 | 0.8596 | 0.8561 | 12 | 5 | maxabs | 0.0000 | 0.0015 | 0.9821 |
| KMNIST | 10000 | 0.7817 | 0.7776 | 12 | 7 | maxabs | 0.0000 | 0.0000 | 0.9688 |

| Dataset | Cycles/sample | DMA/sample | MAC/sample | Stall/sample | MACs/cycle | DMA words/sample |
|---------|---------------|------------|------------|--------------|------------|----------------|

| MNIST | 10000 | 10000/10000 | 0.9576 | 14240.72 | 2982.0 | 796.0 | 0.0 | 0.8921 | 994.0 |
| FMNIST | 10000 | 10000/10000 | 0.8561 | 14240.50 | 2982.0 | 796.0 | 0.0 | 0.8921 | 994.0 |
| KMNIST | 10000 | 10000/10000 | 0.7776 | 14240.58 | 2982.0 | 796.0 | 0.0 | 0.8921 | 994.0 |

## Speedup vs scalar (1000-image subset, bit-exact both)

| MNIST | 1 | 1000 | 14240.70 | 112390.20 | 7.892x | 1000/1000 |
| MNIST | 10 | 1000 | 23605.20 | 170350.20 | 7.217x | 1000/1000 |
| MNIST | 50 | 1000 | 65225.20 | 427950.20 | 6.561x | 1000/1000 |
| FMNIST | 1 | 1000 | 14240.52 | 112390.17 | 7.892x | 1000/1000 |
| FMNIST | 10 | 1000 | 23605.02 | 170350.17 | 7.217x | 1000/1000 |
| FMNIST | 50 | 1000 | 65225.02 | 427950.17 | 6.561x | 1000/1000 |
| KMNIST | 1 | 1000 | 14240.61 | 112390.11 | 7.892x | 1000/1000 |
| KMNIST | 10 | 1000 | 23605.11 | 170350.11 | 7.217x | 1000/1000 |
| KMNIST | 50 | 1000 | 65225.11 | 427950.11 | 6.561x | 1000/1000 |

## Per-FSM-state cycle breakdown (MNIST, latency 1, 10,000 images)

| State | Cycles/sample | % of busy |
|-------|---------------|------------|
| idle | 809.2 | n/a (outside busy) |
| resp | 52.2 | 0.4% |
| ld_run | 994.0 | 7.4% |
| ld_wait | 1988.0 | 14.8% |
| ex_clear | 7.0 | 0.1% |
| ex_rd_in | 796.0 | 5.9% |
| ex_cap_in | 796.0 | 5.9% |
| ex_rd_w | 3184.0 | 23.7% |
| ex_cap_w | 3184.0 | 23.7% |
| ex_mac_load | 796.0 | 5.9% |
| ex_mac_run | 796.0 | 5.9% |
| ex_next | 796.0 | 5.9% |
| ex_pp | 35.0 | 0.3% |
| ex_write | 7.0 | 0.1% |

`idle` cycles are outside accelerator busy time, so its percentage is not part
of the busy sum; all other rows sum to `accel_busy_per_sample` (within counter
snapshot granularity). Source: `results/phase6/mnist_accel_lat1_n10000.json`
(`cycles.state_cycles_per_sample`).

## Weight reuse (resident vs reload, 10,000 images)

| MNIST | 14240.72 | 21395.47 | 1.502x | 994.0 | 3376.0 | 2382.0 | 10000/10000 |
| FMNIST | 14240.50 | 21395.25 | 1.502x | 994.0 | 3376.0 | 2382.0 | 10000/10000 |
| KMNIST | 14240.58 | 21395.33 | 1.502x | 994.0 | 3376.0 | 2382.0 | 10000/10000 |

Reload costs ~1.50x more cycles/sample and ~3.39x more DMA words/sample;
resident weights save ~2382 DMA words/sample.

## Conclusion

Per-sample breakdown (MNIST, latency 1, resident weights): total ≈ 14241
cycles/sample, of which DMA ≈ 2982 (21%),
MAC-state ≈ 796 (6%), and
FSM/control/other ≈ 9650 (68%). The
accelerator is **FSM-overhead bound** rather than memory bound: the per-state
table shows the fixed control walk around each output tile (activation/weight
read-capture, MAC load/run, next-tile, post-process, write) dominates, so the
4-lane MAC array is starved by control rather than by memory bandwidth. Zero
stall cycles confirms memory is not the bottleneck. Top non-MAC states:
ex_rd_w 3184.0 cycles/sample (23.7% of busy: read weight row tile from scratchpad); ex_cap_w 3184.0 cycles/sample (23.7% of busy: capture weight tile into PE operands); ld_wait 1988.0 cycles/sample (14.8% of busy: wait for DMA read response). MACs/cycle end-to-end ≈ 0.892. Speedup
degrades gracefully with memory latency (7.89x @lat1 → 6.56x @lat50)
because DMA waits grow with latency while FSM overhead is fixed.

See `results/phase6/mnist_accel_lat1_n10000.json` (and fmnist/kmnist) for the
per-FSM-state cycle breakdown (`cycles.state_cycles_per_sample`).

## Baseline cycles/MAC

Both scalar and accelerator execute the same 12,704 MACs/sample
(784×16 + 16×10). Measured from results/phase6/derived.json at latency 1:

- Scalar RV32IM reference: 112390 cycles/sample ÷ 12,704 MACs =
  8.85 cycles/MAC.
- Accelerator: 14241 cycles/sample ÷ 12,704 MACs =
  1.12 cycles/MAC.
- Speedup = 112390 / 14241 = 7.89x, identical to
  the cycles/MAC ratio because the MAC count is the same on both sides.

The accelerator's 1.12 cycles/MAC is limited by FSM/control
overhead (9650 other cycles/sample), not by the MAC array itself, which
sustains ~16 MACs/cycle in its MAC_RUN state.

