# Generic Yosys synthesis for a single top module.
# Usage: yosys -s synth/synth_one.tcl -p "set top MODULE"  (top passed via -p)
# Each run reads all synth-safe RTL files, elaborates the given top, runs
# proc/opt/fsm/techmap and prints cell/FF/latch counts + longest path proxy.
# Real PPA is UNMEASURED (no Sky130/OpenLane/OpenROAD/OpenSTA); these are
# clearly labeled logic-proxy numbers only.

read_verilog -sv synth/rtl/mac_pe.sv
read_verilog -sv synth/rtl/mac_array.sv
read_verilog -sv synth/rtl/post_process.sv
read_verilog -sv synth/rtl/scratchpad.sv
read_verilog -sv synth/rtl/top_accelerator.sv
read_verilog -sv synth/rtl/rv32im_core.sv
read_verilog -sv synth/rtl/top.sv

hierarchy -top $top
proc
opt
fsm
opt
techmap
opt
stat
select -assert-top $top
ltp
echo "=== DONE $top ==="
