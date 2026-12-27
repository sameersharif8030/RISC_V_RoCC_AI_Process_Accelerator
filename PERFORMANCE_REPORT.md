# Performance Report

Measured from results/phase6/derived.json (full 10,000-image runs, latency 1,
weight-resident unless noted).

## Full-run table

| MNIST | 10000 | 0.9571 | 0.9576 | 12 | 6 | maxabs | 0.0000 | 0.0000 | 0.9892 |
| FMNIST | 10000 | 0.8596 | 0.8561 | 12 | 5 | maxabs | 0.0000 | 0.0015 | 0.9821 |
| KMNIST | 10000 | 0.7817 | 0.7776 | 12 | 7 | maxabs | 0.0000 | 0.0000 | 0.9688 |

| Dataset | Cycles/sample | DMA/sample | MAC/sample | Stall/sample | MACs/cycle | DMA words/sample |
|---------|---------------|------------|------------|--------------|------------|----------------|

| MNIST | 10000 | 10000/10000 | 0.9576 | 14193.47 | 2982.0 | 796.0 | 0.0 | 0.8951 | 994.0 |
| FMNIST | 10000 | 10000/10000 | 0.8561 | 14193.25 | 2982.0 | 796.0 | 0.0 | 0.8951 | 994.0 |
| KMNIST | 10000 | 10000/10000 | 0.7776 | 14193.33 | 2982.0 | 796.0 | 0.0 | 0.8951 | 994.0 |

## Speedup vs scalar (1000-image subset, bit-exact both)

| MNIST | 1 | 1000 | 14193.45 | 112390.20 | 7.918x | 1000/1000 |
| MNIST | 10 | 1000 | 23557.95 | 170350.20 | 7.231x | 1000/1000 |
| MNIST | 50 | 1000 | 65177.95 | 427950.20 | 6.566x | 1000/1000 |
| FMNIST | 1 | 1000 | 14193.27 | 112390.17 | 7.919x | 1000/1000 |
| FMNIST | 10 | 1000 | 23557.77 | 170350.17 | 7.231x | 1000/1000 |
| FMNIST | 50 | 1000 | 65177.77 | 427950.17 | 6.566x | 1000/1000 |
| KMNIST | 1 | 1000 | 14193.36 | 112390.11 | 7.918x | 1000/1000 |
| KMNIST | 10 | 1000 | 23557.86 | 170350.11 | 7.231x | 1000/1000 |
| KMNIST | 50 | 1000 | 65177.86 | 427950.11 | 6.566x | 1000/1000 |

## Weight reuse (resident vs reload, 10,000 images)

| MNIST | 14193.47 | 21348.22 | 1.504x | 994.0 | 3376.0 | 2382.0 | 10000/10000 |
| FMNIST | 14193.25 | 21348.00 | 1.504x | 994.0 | 3376.0 | 2382.0 | 10000/10000 |
| KMNIST | 14193.33 | 21348.08 | 1.504x | 994.0 | 3376.0 | 2382.0 | 10000/10000 |

Reload costs ~1.50x more cycles/sample and ~3.39x more DMA words/sample;
resident weights save ~2382 DMA words/sample.

## Conclusion

Per-sample breakdown (latency 1, resident weights): total ≈ 14193
cycles/sample, of which DMA ≈ 2982 (21%), MAC-state ≈ 796 (6%), and
FSM/control/other ≈ 9649 (68%). The accelerator is **FSM-overhead bound** rather
than memory bound: every output group of 4 columns pays fixed per-tile overhead
(LD_IN → CAP_IN → LD_W ×4 → CAP_W → MAC_LOAD → MAC_RUN → NEXT → PP ×4 → WRITE)
plus per-command handshake latency, so the 4-lane MAC array is starved by
control rather than by memory bandwidth. Zero stall cycles confirms memory is
not the bottleneck. MACs/cycle end-to-end ≈ 0.895. Speedup
degrades gracefully with memory latency (7.92x @lat1 → 6.57x @lat50) because
DMA waits grow with latency while FSM overhead is fixed.

See `results/phase6/mnist_accel_lat1_n10000.json` (and fmnist/kmnist) for the
per-FSM-state cycle breakdown (`cycles.state_cycles_per_sample`).

## Baseline cycles/MAC

Both scalar and accelerator execute the same 12,704 MACs/sample
(784×16 + 16×10). Measured from results/phase6/derived.json at latency 1:

- Scalar RV32IM reference: 112390 cycles/sample ÷ 12,704 MACs =
  8.85 cycles/MAC.
- Accelerator: 14193 cycles/sample ÷ 12,704 MACs =
  1.12 cycles/MAC.
- Speedup = 112390 / 14193 = 7.92x, identical to
  the cycles/MAC ratio because the MAC count is the same on both sides.

The accelerator's 1.12 cycles/MAC is limited by FSM/control overhead (9649
other cycles/sample), not by the MAC array itself, which sustains ~16 MACs/cycle
in its MAC_RUN state.

