#!/usr/bin/env python3
"""Mutation sanity checks for rv32im_core: apply one RTL bug at a time,
run the full core regression, require detection (failed > 0), restore RTL.
Writes logs/mut_<name>.log and logs/mutation_results.txt."""
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RTL = os.path.join(ROOT, "rtl", "rv32im_core.sv")
SIM = os.path.join(ROOT, "sim", "run_core_tests.py")
LOGS = os.path.join(ROOT, "logs")

MUTATIONS = [
    ("ALU-ADD", [("assign alu_sum = alu_a + alu_b;",
                  "assign alu_sum = alu_a - alu_b;")]),
    ("BEQ-inverted", [("3'b000: ex_branch_taken = alu_eq;",
                       "3'b000: ex_branch_taken = !alu_eq;")]),
    ("BNE-inverted", [("3'b001: ex_branch_taken = !alu_eq;",
                       "3'b001: ex_branch_taken = alu_eq;")]),
    ("BLT-inverted", [("3'b100: ex_branch_taken = alu_lt;",
                       "3'b100: ex_branch_taken = !alu_lt;")]),
    ("BGE-inverted", [("3'b101: ex_branch_taken = !alu_lt;",
                       "3'b101: ex_branch_taken = alu_lt;")]),
    ("BLTU-inverted", [("3'b110: ex_branch_taken = alu_ltu;",
                        "3'b110: ex_branch_taken = !alu_ltu;")]),
    ("BGEU-inverted", [("3'b111: ex_branch_taken = !alu_ltu;",
                        "3'b111: ex_branch_taken = alu_ltu;")]),
    ("CSR-mcycle", [("mcycle <= mcycle + 64'd1;",
                     "mcycle <= mcycle + 64'd2;")]),
    ("JAL-JALR", [("ex_pc + 32'd4", "ex_pc")] ),
    ("LB-to-LW",
     [("3'b000: load_resp_val = {{24{dmem_resp_rdata[7]}}, dmem_resp_rdata[7:0]};   // LB",
       "3'b000: load_resp_val = {24'b0, dmem_resp_rdata[7:0]}; // LB")]),
    ("store-sz", [("assign dmem_req_size   = ex_funct3[1:0];",
                   "assign dmem_req_size   = 2'b10;")]),
]


def main():
    orig = open(RTL).read()
    os.makedirs(LOGS, exist_ok=True)
    rows = []
    try:
        for name, substs in MUTATIONS:
            text = orig
            for old, new in substs:
                count = text.count(old)
                if old == "ex_pc + 32'd4":
                    if count < 1:
                        raise RuntimeError("pattern not found: " + old)
                elif count != 1:
                    raise RuntimeError("pattern count %d for %s" % (count, old))
                text = text.replace(old, new)
            with open(RTL, "w") as f:
                f.write(text)
            r = subprocess.run([sys.executable, SIM], capture_output=True, text=True)
            out = r.stdout
            log_path = os.path.join(LOGS, "mut_%s.log" % name)
            with open(log_path, "w") as f:
                f.write(out)
            summary = [ln for ln in out.splitlines() if ln.startswith("SUMMARY")]
            fails = [ln for ln in out.splitlines() if ln.startswith("FAIL")]
            if not summary:
                raise RuntimeError("no SUMMARY for %s: %s" % (name, r.stderr[:500]))
            nfail = int(summary[-1].split("failed=")[1])
            if nfail == 0:
                raise RuntimeError("MUTATION NOT DETECTED: " + name)
            first = fails[0] if fails else "(none)"
            rows.append("%s :: FAIL=%d :: FIRST=%s" % (name, nfail, first))
            print(rows[-1], flush=True)
    finally:
        with open(RTL, "w") as f:
            f.write(orig)
    with open(os.path.join(LOGS, "mutation_results.txt"), "w") as f:
        f.write("\n".join(rows) + "\n")
    print("Wrote %d mutation results" % len(rows))


if __name__ == "__main__":
    main()
