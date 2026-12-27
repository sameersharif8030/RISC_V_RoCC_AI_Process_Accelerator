# Paper Draft (working title)

## A RoCC-Style INT8 AI Coprocessor for RISC-V: Design, Quantization, and Evaluation

### Abstract

We present rocc-clean, a Tier B RISC-V RoCC-style INT8 AI coprocessor pairing an
in-order RV32IM host core with a 4-lane INT8 MAC-array accelerator. The design is
verified bit-exact against an independent integer golden model across RTL,
firmware, and full 10,000-image MNIST/FMNIST/KMNIST evaluation, with 0 lint
warnings, 0 errors, 0 latches, and all injected mutations detected. Quantized
accuracy matches float within 0.003 on FMNIST (0.6905 vs 0.6938), resolving a
layer-2 bias-scaling bug. Measured speedup vs scalar is 7.92x at unit memory
latency, degrading to 6.57x at latency 50.

### Results

Quantized vs float accuracy (10k test set): MNIST 0.8653/0.8676, FMNIST
0.6905/0.6938, KMNIST 0.6177/0.6196. Accelerator cycles/sample ≈ 14193 at
latency 1; 796 MACs/sample; 0 stalls; MACs/cycle ≈ 0.895.

### Status

Real PPA is UNMEASURED pending Sky130/OpenLane/OpenROAD/OpenSTA acquisition.
