# Performance Report

Measured from results/phase6/derived.json (full 10,000-image runs, latency 1,
weight-resident unless noted).

## Full-run table

| MNIST | 10000 | 0.8676 | 0.8653 | 13 | 6 | maxabs | 0.0000 | 0.0000 | 0.9875 |
| FMNIST | 10000 | 0.6938 | 0.6905 | 13 | 9 | maxabs | 0.0000 | 0.0000 | 0.9120 |
| KMNIST | 10000 | 0.6196 | 0.6177 | 13 | 6 | maxabs | 0.0000 | 0.0002 | 0.9711 |

| Dataset | Cycles/sample | DMA/sample | MAC/sample | Stall/sample | MACs/cycle | DMA words/sample |
|---------|---------------|------------|------------|--------------|------------|----------------|

| MNIST | 10000 | 10000/10000 | 0.8653 | 14193.46 | 2982.0 | 796.0 | 0.0 | 0.8951 | 994.0 |
| FMNIST | 10000 | 10000/10000 | 0.6905 | 14193.64 | 2982.0 | 796.0 | 0.0 | 0.8950 | 994.0 |
| KMNIST | 10000 | 10000/10000 | 0.6177 | 14193.10 | 2982.0 | 796.0 | 0.0 | 0.8951 | 994.0 |

## Speedup vs scalar (1000-image subset, bit-exact both)

| MNIST | 1 | 1000 | 14193.43 | 112390.18 | 7.918x | 1000/1000 |
| MNIST | 10 | 1000 | 23557.93 | 170350.18 | 7.231x | 1000/1000 |
| MNIST | 50 | 1000 | 65177.93 | 427950.18 | 6.566x | 1000/1000 |
| FMNIST | 1 | 1000 | 14193.68 | 112390.43 | 7.918x | 1000/1000 |
| FMNIST | 10 | 1000 | 23558.18 | 170350.43 | 7.231x | 1000/1000 |
| FMNIST | 50 | 1000 | 65178.18 | 427950.43 | 6.566x | 1000/1000 |
| KMNIST | 1 | 1000 | 14193.14 | 112389.89 | 7.919x | 1000/1000 |
| KMNIST | 10 | 1000 | 23557.64 | 170349.89 | 7.231x | 1000/1000 |
| KMNIST | 50 | 1000 | 65177.64 | 427949.89 | 6.566x | 1000/1000 |

## Weight reuse (resident vs reload, 10,000 images)

| MNIST | 14193.46 | 21348.21 | 1.504x | 994.0 | 3376.0 | 2382.0 | 10000/10000 |
| FMNIST | 14193.64 | 21348.39 | 1.504x | 994.0 | 3376.0 | 2382.0 | 10000/10000 |
| KMNIST | 14193.10 | 21347.85 | 1.504x | 994.0 | 3376.0 | 2382.0 | 10000/10000 |

Reload costs ~1.50x more cycles/sample and ~3.39x more DMA words/sample;
resident weights save ~2382 DMA words/sample.

## Conclusion

MACs/cycle end-to-end ≈ 0.895, zero stall cycles, accelerator is memory-DMA
bound rather than compute bound. Speedup degrades gracefully with memory
latency (7.92x @lat1 → 6.57x @lat50).
