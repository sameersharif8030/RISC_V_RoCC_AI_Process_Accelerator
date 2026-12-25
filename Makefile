# Top-level Makefile for rocc-clean
# One command reproduces each result. Seeds are explicit and logged.
.PHONY: all lint test sim synth report clean phase-0 phase-1 phase-2 phase-3 phase-4 phase-5 phase-6 phase-7 phase-8 phase-9

# Tools
VERILATOR ?= verilator
IVL ?= iverilog
YOSYS ?= yosys
PYTHON ?= python3
RISCV_GCC ?= riscv64-elf-gcc

RTL_DIR = rtl
SIM_DIR = sim
PY_DIR = python
GOLDEN_DIR = golden
FW_DIR = fw
LOGS_DIR = logs
RESULTS_DIR = results
DOCS_DIR = docs

# Default sim config
ARRAY_N ?= 4
SPAD_DEPTH ?= 1024
MEM_LATENCY ?= 10

all: lint test synth

lint:
	@echo "== lint: Verilator =="
	$(VERILATOR) --lint-only -Wall -Wno-fatal --top-module tb_top $(RTL_DIR)/*.sv $(SIM_DIR)/tb_top.sv 2>&1 | tee $(LOGS_DIR)/lint.log
	@echo "== lint: shell scripts =="
	shellcheck -s bash sw/*.sh sim/*.sh tools/*.sh 2>&1 | tee $(LOGS_DIR)/lint_shell.log || true
	@echo "== lint: python =="
	ruff check $(PY_DIR) $(GOLDEN_DIR) tools 2>&1 | tee $(LOGS_DIR)/lint_python.log || true

test: sim
	@echo "== test: run regression =="
	$(MAKE) sim MEM_LATENCY=1
	$(MAKE) sim MEM_LATENCY=10
	$(MAKE) sim MEM_LATENCY=50

sim:
	@mkdir -p $(LOGS_DIR) $(RESULTS_DIR)
	$(IVL) -g2012 -o $(LOGS_DIR)/tb_top $(RTL_DIR)/*.sv $(SIM_DIR)/tb_top.sv && \
	vvp $(LOGS_DIR)/tb_top +mem_latency=$(MEM_LATENCY) +array_n=$(ARRAY_N) +spad_depth=$(SPAD_DEPTH) > $(LOGS_DIR)/sim.log 2>&1; \
	echo "exit=$$?"; \
	tail -20 $(LOGS_DIR)/sim.log

synth:
	@echo "== synth: Yosys generic =="
	$(YOSYS) -p 'read_verilog -sv $(RTL_DIR)/top_accelerator.sv; hierarchy -top top_accelerator; proc; opt; fsm; opt; techmap; opt; stat' 2>&1 | tee $(LOGS_DIR)/synth.log || true

report:
	@echo "== report: generate docs from results/ =="
	$(PYTHON) tools/gen_report.py

clean:
	rm -rf $(LOGS_DIR)/*.log $(LOGS_DIR)/tb_top obj_dir sim_build *.vcd *.fst
	rm -rf $(RESULTS_DIR)/*.json $(RESULTS_DIR)/*.csv
	mkdir -p $(LOGS_DIR) $(RESULTS_DIR)
