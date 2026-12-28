# Paper Draft (working title)

## A RoCC-Style INT8 AI Coprocessor for RISC-V: Design, Quantization, and Evaluation

### Abstract

We present rocc-clean, a Tier B RISC-V RoCC-style INT8 AI coprocessor pairing an
in-order RV32IM host core with a 4-lane INT8 MAC-array accelerator. The design is
verified bit-exact against an independent integer golden model across RTL,
firmware, and full 10,000-image MNIST/FMNIST/KMNIST evaluation, with 0 lint
warnings, 0 errors, 0 latches, and all injected mutations detected. Quantized
accuracy matches float within 0.0041 across datasets, resolving a
layer-2 bias-scaling bug. Measured speedup vs scalar is 10.17x at unit memory
latency, degrading to 6.90x at latency 50.

### Results

Quantized vs float accuracy (10k test set): MNIST 0.9576/0.9571, FMNIST
0.8561/0.8596, KMNIST 0.7776/0.7817. Accelerator cycles/sample ≈ 11050 at
latency 1; MAC-state cycles/sample ≈ 796; 0 stalls; MACs/cycle ≈ 1.150.

### Status

Real PPA is UNMEASURED pending Sky130/OpenLane/OpenROAD/OpenSTA acquisition.
