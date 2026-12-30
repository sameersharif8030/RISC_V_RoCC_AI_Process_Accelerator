#!/usr/bin/env python3
"""Mutation sanity checks for top_accelerator: inject one RTL bug at a time,
rebuild the accelerator testbench, require the regression to detect it
(errors > 0), restore the RTL, and record logs/mut_accel_<name>.log."""
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RTL = os.path.join(ROOT, "rtl", "top_accelerator.sv")
SRCS = [
    os.path.join(ROOT, "rtl", f)
    for f in ("top_accelerator.sv", "mac_pe.sv", "mac_array.sv",
              "post_process.sv", "scratchpad.sv")
]
TB = os.path.join(ROOT, "sim", "tb_top_accelerator.cpp")
LOGS = os.path.join(ROOT, "logs")
OBJ = os.path.join(ROOT, "obj_dir_accel_mut")
INC = "/usr/share/verilator/include"

MUTATIONS = [
    ("shift-slot",
     [("pp_shift_c = cfg_reg[5][DATA_W-1:0];",
       "pp_shift_c = cfg_reg[6][DATA_W-1:0];")]),
    ("bias-skip",
     [("pp_bias_c  = bias_reg[{ex_group[1:0], pp_col[1:0]}];",
       "pp_bias_c  = '0;")]),
    ("opcode-any",
     [("assign opcode_ok = (rocc_cmd_funct7 <= CMD_PERF_RD);",
       "assign opcode_ok = 1'b1;")]),
    ("clear-acc-off",
     [("                mac_clear_acc = 1'b1;",
       "                mac_clear_acc = 1'b0;")]),
    ("raw-select-off",
     [("if (rocc_cmd_rs1[4])",
       "if (1'b0)")]),
    ("waddr-ktile-zero",
     [("                      {32'd0, ex_ktile};",
       "                      64'd0;")]),
    ("weight-read-off-by-one",
     [("w_addr_next = w_addr_wide[SPAD_ADDR_W-1:0] + ex_wpr_r[SPAD_ADDR_W-1:0];",
        "w_addr_next = w_addr_wide[SPAD_ADDR_W-1:0] + ex_wpr_r[SPAD_ADDR_W-1:0] + 1;")]),
    ("capture-one-cycle-late",
     [("                    w_word[ex_wcol] <= spad_rdata[31:0];",
        "                    w_word[ex_wcol] <= 32'd0;")]),
    ("last-word-skipped",
     [("                    if (ex_wcol == 2'd3)",
        "                    if (ex_wcol == 2'd2)")]),
]


def build_and_run():
    r = subprocess.run(
        ["verilator", "--cc", *SRCS, "--top-module", "top_accelerator",
         "--Mdir", OBJ, "--build", "-CFLAGS", "-O2"],
        cwd=ROOT, capture_output=True, text=True)
    if r.returncode != 0:
        return None, r.stderr[-2000:]
    r = subprocess.run(
        ["g++", "-O2", "-I", OBJ, "-I", INC, TB,
         os.path.join(OBJ, "Vtop_accelerator__ALL.a"),
         os.path.join(INC, "verilated.cpp"),
         os.path.join(INC, "verilated_threads.cpp"),
         "-o", os.path.join(OBJ, "tb_top_accelerator"), "-lpthread"],
        cwd=ROOT, capture_output=True, text=True)
    if r.returncode != 0:
        return None, r.stderr[-2000:]
    r = subprocess.run([os.path.join(OBJ, "tb_top_accelerator"), "424242"],
                       cwd=ROOT, capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr


def main():
    orig = open(RTL).read()
    os.makedirs(LOGS, exist_ok=True)
    rows = []
    try:
        for name, substs in MUTATIONS:
            text = orig
            for old, new in substs:
                if text.count(old) != 1:
                    raise RuntimeError(
                        "pattern count %d for %s in %s" % (text.count(old), old, name))
                text = text.replace(old, new)
            with open(RTL, "w") as f:
                f.write(text)
            rc, out = build_and_run()
            with open(os.path.join(LOGS, "mut_accel_%s.log" % name), "w") as f:
                f.write(out if out else "BUILD/RUN FAILED\n")
            if rc is None:
                raise RuntimeError("build failed for %s: %s" % (name, out))
            summary = [ln for ln in out.splitlines() if ln.startswith("SUMMARY")]
            if not summary:
                raise RuntimeError("no SUMMARY for %s" % name)
            nerr = int(summary[-1].split("errors=")[1].split()[0])
            if nerr == 0:
                raise RuntimeError("MUTATION NOT DETECTED: " + name)
            first = next((ln for ln in out.splitlines() if ln.startswith("FAIL")),
                         "(none)")
            rows.append("%s :: errors=%d :: FIRST=%s" % (name, nerr, first))
            print(rows[-1], flush=True)
    finally:
        with open(RTL, "w") as f:
            f.write(orig)
    with open(os.path.join(LOGS, "mutation_accel_results.txt"), "w") as f:
        f.write("\n".join(rows) + "\n")
    print("Wrote %d accelerator mutation results" % len(rows))


if __name__ == "__main__":
    sys.exit(main())
