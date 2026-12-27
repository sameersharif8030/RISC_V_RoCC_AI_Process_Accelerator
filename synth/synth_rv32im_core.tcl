read_verilog -sv synth/rtl/mac_pe.sv
read_verilog -sv synth/rtl/mac_array.sv
read_verilog -sv synth/rtl/post_process.sv
read_verilog -sv synth/rtl/scratchpad.sv
read_verilog -sv synth/rtl/top_accelerator.sv
read_verilog -sv synth/rtl/rv32im_core.sv
read_verilog -sv synth/rtl/top.sv
hierarchy -top rv32im_core
proc
opt
fsm
opt
techmap
opt
flatten
stat -top rv32im_core
ltp
