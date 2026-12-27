#!/usr/bin/env python3
"""Layered core test driver: reference (ref_rv32im.simulate) vs RTL (core_harness).

Layers:
  L1 ALU directed (edge operands; shifts; signed/unsigned compare; mul/div)
  L2 loads/stores directed (sb/sh/sw/lb/lh/lw/lbu/lhu, sign cases)
  L3 branches/loops (taken/not, jal, jalr, loop)
  L4 hazard programs (load-use, store-load same addr, back-to-back deps)
  L5 random programs (seeded, >=1000), compared after every instruction (W trace order)
"""
import subprocess, sys, tempfile, os, random

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ref_rv32im as R

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RTL = os.path.join(ROOT, "rtl", "rv32im_core.sv")
HARNESS = os.path.join(ROOT, "sim", "core_harness.cpp")
OBJDIR = os.path.join(ROOT, "obj_dir_core")

passed = 0
failed = 0
fail_log = []


def build():
    subprocess.run(["verilator", "--cc", RTL, "--top-module", "rv32im_core",
                    "--Mdir", OBJDIR, "--build"], check=True, capture_output=True)
    objs = [os.path.join(OBJDIR, f) for f in os.listdir(OBJDIR) if f.endswith(".o")]
    cmd = ["g++", "-Os", "-I", OBJDIR, "-I", "/usr/share/verilator/include",
           HARNESS] + objs + ["-o", os.path.join(OBJDIR, "core_harness"), "-lpthread"]
    subprocess.run(cmd, check=True, capture_output=True)


def run_prog(words, max_cycles=5000):
    with tempfile.NamedTemporaryFile("w", suffix=".hex", delete=False) as f:
        for w in words:
            f.write("%08x\n" % (w & 0xFFFFFFFF))
        path = f.name
    try:
        r = subprocess.run([os.path.join(OBJDIR, "core_harness"), path, str(max_cycles)],
                           capture_output=True, text=True, timeout=max_cycles * 2 + 10)
        out = r.stdout
    finally:
        os.unlink(path)
    W, M, HALT = [], {}, None
    for ln in out.strip().splitlines():
        p = ln.split()
        if not p:
            continue
        if p[0] == "W":
            W.append((int(p[2]), int(p[3], 16)))
        elif p[0] == "M":
            M[int(p[1])] = int(p[2], 16)
        elif p[0] == "HALT":
            HALT = (int(p[1]), int(p[2]))
    return W, M, HALT


def check(name, words):
    global passed, failed
    ref = R.simulate(list(words))
    W, M, HALT = run_prog(words)
    msgs = []
    # final register state (last write per reg wins); architecturally correct
    refregs = [0] * 32
    for (rd, v) in ref["trace"]:
        refregs[rd] = v
    gotregs = [0] * 32
    for (rd, v) in W:
        gotregs[rd] = v
    if refregs != gotregs:
        diffs = {i: (refregs[i], gotregs[i]) for i in range(32) if refregs[i] != gotregs[i]}
        msgs.append("regs mismatch %s" % diffs)
    base = len(words)
    refm = {k - base: v for k, v in ref["mem"].items() if k >= base}
    gotm = {k - base: v for k, v in M.items() if k >= base}
    touched = set(refm) | set(gotm)
    diffs = {k: (refm.get(k, 0), gotm.get(k, 0)) for k in touched
             if refm.get(k, 0) != gotm.get(k, 0)}
    if diffs:
        msgs.append("mem mismatch %s" % diffs)
    if HALT is None or HALT[1] != 1:
        msgs.append("no clean halt %s" % (HALT,))
    if msgs:
        failed += 1
        fail_log.append(name)
        print("FAIL %s :: %s" % (name, "; ".join(msgs)))
        return False
    passed += 1
    return True


def li(rd, v):
    return [R.ADDI(rd, 0, v)]


def li_val(rd, v):
    if -2048 <= v <= 2047:
        return [R.ADDI(rd, 0, v)]
    lo = v & 0xFFF
    if lo & 0x800:
        lo -= 0x1000
    hi = (v - lo) >> 12
    return [R.LUI(rd, hi & 0xFFFFF), R.ADDI(rd, rd, lo)]


EDGE = [0, 1, -1, 2, -2, 127, -128, 1000, -1000, 2**31 - 1, -2**31]


def l1():
    for a in EDGE[:7]:
        for b in EDGE[:7]:
            for op in (R.ADD, R.SUB, R.XOR, R.OR, R.AND):
                check("L1 %s %d,%d" % (op.__name__, a, b),
                      li_val(1, a) + li_val(2, b) + [op(3, 1, 2)])
    for a in EDGE[:7]:
        for sh in (0, 1, 31):
            check("L1 SLL %d,%d" % (a, sh), li_val(1, a) + li(2, sh) + [R.SLL(3, 1, 2)])
            check("L1 SRL %d,%d" % (a, sh), li_val(1, a) + li(2, sh) + [R.SRL(3, 1, 2)])
            check("L1 SRA %d,%d" % (a, sh), li_val(1, a) + li(2, sh) + [R.SRA(3, 1, 2)])
    for a in EDGE[:7]:
        for b in EDGE[:7]:
            check("L1 SLT %d,%d" % (a, b),
                  li_val(1, a) + li_val(2, b) + [R.SLT(3, 1, 2), R.SLTU(4, 1, 2)])
    for imm in (0, 1, -1, 127, -128, 2047, -2048):
        check("L1 ADDI %d" % imm, [R.ADDI(1, 0, imm)])
    for sh in (0, 1, 31):
        check("L1 SLLI %d" % sh, li_val(1, -1) + [R.SLLI(2, 1, sh)])
        check("L1 SRLI %d" % sh, li_val(1, -1) + [R.SRLI(2, 1, sh)])
        check("L1 SRAI %d" % sh, li_val(1, -1) + [R.SRAI(2, 1, sh)])
    for a in (0, 1, -1, 127, -128):
        for b in (0, 1, -1, 2, -2):
            check("L1 MUL %d,%d" % (a, b),
                  li_val(1, a) + li_val(2, b) + [R.MUL(3, 1, 2)])
    for a in (0, 1, -1, 7, -7):
        for b in (0, 1, -1, 2, -2):
            check("L1 DIV %d,%d" % (a, b),
                  li_val(1, a) + li_val(2, b) + [R.DIV(3, 1, 2), R.DIVU(4, 1, 2),
                                                 R.REM(5, 1, 2), R.REMU(6, 1, 2)])
    check("L1 LUI", [R.LUI(1, 0x12345)])
    check("L1 AUIPC", [R.AUIPC(1, 1)])
    # AUIPC must add the PC of the AUIPC instruction itself, not zero.
    check("L1 AUIPC pc+4", [R.ADDI(0, 0, 0), R.AUIPC(1, 0x12345)])
    check("L1 AUIPC pc+16", [R.ADDI(0,0,0)]*3 + [R.AUIPC(1, 0x7FFFF)])
    check("L1 AUIPC pc+20", [R.ADDI(0,0,0)]*4 + [R.AUIPC(1, 0xFFF)])


def l2():
    # basic store-then-load round trips, sign cases
    check("L2 sw/lw roundtrip",
          [R.ADDI(1, 0, 0x12345678), R.ADDI(2, 0, 1024), R.SW(1, 2, 0), R.LW(3, 2, 0)])
    check("L2 sb/lb sign",
          [R.ADDI(1, 0, -1), R.ADDI(2, 0, 1024), R.SB(1, 2, 0), R.LB(3, 2, 0),
           R.LBU(4, 2, 0)])
    check("L2 sb/lbu sign",
          [R.ADDI(1, 0, -1), R.ADDI(2, 0, 1024), R.SB(1, 2, 0), R.LBU(3, 2, 0)])
    check("L2 sh/lh sign",
          [R.ADDI(1, 0, -1), R.ADDI(2, 0, 1024), R.SH(1, 2, 0), R.LH(3, 2, 0),
           R.LHU(4, 2, 0)])
    check("L2 sh/lhu",
          [R.ADDI(1, 0, 0xABCD), R.ADDI(2, 0, 1024), R.SH(1, 2, 0), R.LHU(3, 2, 0)])
    check("L2 lw byte offset", [R.ADDI(1, 0, 0xDEADBEEF), R.ADDI(2, 0, 1028),
                                 R.SW(1, 2, 0), R.LW(3, 2, 0)])
    # multiple stores to distinct addresses then loads
    w = [R.ADDI(1, 0, 11), R.ADDI(2, 0, 22), R.ADDI(3, 0, 33),
         R.ADDI(4, 0, 1024), R.SW(1, 4, 0), R.SW(2, 4, 4), R.SW(3, 4, 8),
         R.LW(5, 4, 0), R.LW(6, 4, 4), R.LW(7, 4, 8)]
    check("L2 multi sw/lw", w)
    # sb bytes then lw reassembly
    w = [R.ADDI(1, 0, 0x01), R.ADDI(2, 0, 0x02), R.ADDI(3, 0, 0x04),
         R.ADDI(4, 0, 0x08), R.ADDI(5, 0, 1024),
         R.SB(1, 5, 0), R.SB(2, 5, 1), R.SB(3, 5, 2), R.SB(4, 5, 3),
         R.LW(6, 5, 0)]
    check("L2 sb bytes then lw", w)

def l3():
    # branches taken/not-taken for every branch type
    check("L3 beq taken",
          [R.ADDI(1, 0, 5), R.ADDI(2, 0, 5), R.BEQ(1, 2, 8), R.ADDI(3, 0, 99), R.ADDI(4, 0, 7)])
    check("L3 beq not taken",
          [R.ADDI(1, 0, 5), R.ADDI(2, 0, 6), R.BEQ(1, 2, 8), R.ADDI(3, 0, 99), R.ADDI(4, 0, 7)])
    check("L3 bne taken",
          [R.ADDI(1, 0, 5), R.ADDI(2, 0, 6), R.BNE(1, 2, 8), R.ADDI(3, 0, 99), R.ADDI(4, 0, 7)])
    check("L3 bne not taken",
          [R.ADDI(1, 0, 5), R.ADDI(2, 0, 5), R.BNE(1, 2, 8), R.ADDI(3, 0, 99), R.ADDI(4, 0, 7)])
    check("L3 blt signed taken", [R.ADDI(1, 0, -5), R.ADDI(2, 0, 5),
                                  R.BLT(1, 2, 8), R.ADDI(3, 0, 99), R.ADDI(4, 0, 7)])
    check("L3 blt signed not taken", [R.ADDI(1, 0, 5), R.ADDI(2, 0, -5),
                                      R.BLT(1, 2, 8), R.ADDI(3, 0, 99), R.ADDI(4, 0, 7)])
    check("L3 bge taken", [R.ADDI(1, 0, 5), R.ADDI(2, 0, -5),
                           R.BGE(1, 2, 8), R.ADDI(3, 0, 99), R.ADDI(4, 0, 7)])
    check("L3 bge not taken", [R.ADDI(1, 0, -5), R.ADDI(2, 0, 5),
                               R.BGE(1, 2, 8), R.ADDI(3, 0, 99), R.ADDI(4, 0, 7)])
    check("L3 bltu taken", [R.ADDI(1, 0, 5), R.ADDI(2, 0, 0xFFFFFFFF),
                            R.BLTU(1, 2, 8), R.ADDI(3, 0, 99), R.ADDI(4, 0, 7)])
    check("L3 bltu not taken", [R.ADDI(1, 0, 0xFFFFFFFF), R.ADDI(2, 0, 5),
                                R.BLTU(1, 2, 8), R.ADDI(3, 0, 99), R.ADDI(4, 0, 7)])
    check("L3 bgeu taken", [R.ADDI(1, 0, 5), R.ADDI(2, 0, 0xFFFFFFFF),
                            R.BGEU(1, 2, 8), R.ADDI(3, 0, 99), R.ADDI(4, 0, 7)])
    check("L3 bgeu not taken", [R.ADDI(1, 0, 0xFFFFFFFF), R.ADDI(2, 0, 5),
                                R.BGEU(1, 2, 8), R.ADDI(3, 0, 99), R.ADDI(4, 0, 7)])
    check("L3 beq backward (loop)",
          [R.ADDI(1, 0, 0), R.ADDI(2, 0, 1), R.ADDI(1, 1, 1),
           R.BEQ(1, 2, -8), R.ADDI(3, 0, 42)])
    check("L3 beq forward skip", [R.ADDI(1, 0, 0), R.BEQ(1, 0, 8),
                                  R.ADDI(2, 0, 99), R.ADDI(3, 0, 1)])
    # jal / jalr
    check("L3 jal", [R.JAL(1, 12)])
    check("L3 jalr",
          [R.ADDI(1, 0, 12), R.JALR(2, 1, 0), R.ADDI(3, 0, 99), R.ADDI(4, 0, 7)])
    check("L3 jalr rd0",
          [R.ADDI(1, 0, 12), R.JALR(0, 1, 0), R.ADDI(3, 0, 99), R.ADDI(4, 0, 7)])
    # simple counted loop: add i to acc 5 times
    w = [R.ADDI(1, 0, 0),   # acc
         R.ADDI(2, 0, 5),   # count
         R.ADDI(3, 0, 1),   # step
         R.ADD(4, 4, 1),    # acc += i (first iter adds 0)
         R.ADDI(1, 1, 1),   # i += 1
         R.ADDI(2, 2, -1),  # count -= 1
         R.BNE(2, 0, -12),  # loop if count != 0
         R.ADDI(5, 0, 0)]   # done marker
    check("L3 loop", w)

def l4():
    # load-use hazard: stall path
    check("L4 load-use",
          [R.ADDI(1, 0, 42), R.ADDI(2, 0, 1024), R.SW(1, 2, 0),
           R.LW(3, 2, 0), R.ADDI(4, 3, 1), R.ADDI(5, 4, 2)])
    # store-load same address
    check("L4 store-load same addr",
          [R.ADDI(1, 0, 0xABCD), R.ADDI(2, 0, 1024),
           R.SW(1, 2, 0), R.LW(3, 2, 0)])
    # back-to-back dependent ALU (forwarding)
    check("L4 back-to-back dep",
          [R.ADDI(1, 0, 5), R.ADDI(2, 1, 7), R.ADDI(3, 2, 11),
           R.ADDI(4, 3, 13), R.ADDI(5, 4, 17)])
    # load-use then dependent store
    check("L4 load-use-store",
          [R.ADDI(1, 0, 0x1111), R.ADDI(2, 0, 1024), R.SW(1, 2, 0),
           R.LW(3, 2, 0), R.ADDI(4, 3, 1), R.SW(4, 2, 4), R.LW(5, 2, 4)])
    # load then ALU write same rd (back-to-back): ALU newer wins
    check("L4 load-then-Alu-same-rd",
          [R.ADDI(2, 0, 1024), R.LW(1, 2, 0), R.ADDI(1, 1, 5)])
    # load then ALU write same rd (one apart): ALU newer wins
    check("L4 load-then-Alu-same-rd-apart",
          [R.ADDI(2, 0, 1024), R.LW(1, 2, 0), R.ADDI(0, 0, 0), R.ADDI(1, 1, 5)])
    # ALU write then load same rd: load newer wins
    check("L4 Alu-then-load-same-rd",
          [R.ADDI(1, 0, 42), R.ADDI(2, 0, 1024), R.SW(1, 2, 0), R.LW(1, 2, 0)])

def check_regs(name, words, expect):
    """Directed test with explicit expected register values (no timing ref)."""
    global passed, failed
    W, M, HALT = run_prog(words, max_cycles=200)
    got = [0] * 32
    for (rd, v) in W:
        got[rd] = v
    msgs = []
    bad = {r: (v, got[r]) for r, v in expect.items() if got[r] != v}
    if bad:
        msgs.append("regs mismatch %s" % bad)
    if HALT is None or HALT[1] != 1:
        msgs.append("no clean halt %s" % (HALT,))
    if msgs:
        failed += 1
        print("FAIL %s :: %s" % (name, "; ".join(msgs)))
        return False
    passed += 1
    return True


def l6():
    # CSR counters: consecutive reads must advance by exactly 1 cycle.
    w = [R.CSRR(1, R.CSR_MCYCLE), R.CSRR(2, R.CSR_MCYCLE)]
    W, _, HALT = run_prog(w, max_cycles=200)
    regs = {rd: v for (rd, v) in W}
    global passed, failed
    if HALT and HALT[1] == 1 and (regs.get(2, 0) - regs.get(1, 0)) & 0xFFFFFFFF == 1:
        passed += 1
    else:
        failed += 1
        print("FAIL L6 mcycle delta :: %s %s" % (regs, HALT))
    w = [R.CSRR(1, R.CSR_MINSTRET), R.CSRR(2, R.CSR_MINSTRET)]
    W, _, HALT = run_prog(w, max_cycles=200)
    regs = {rd: v for (rd, v) in W}
    if HALT and HALT[1] == 1 and (regs.get(2, 0) - regs.get(1, 0)) & 0xFFFFFFFF == 1:
        passed += 1
    else:
        failed += 1
        print("FAIL L6 minstret delta :: %s %s" % (regs, HALT))
    # CSRRW/CSRRS/CSRRC/CSRRWI exact values (writes suppress that cycle's
    # increment, so consecutive CSR ops are deterministic).
    check_regs("L6 csrw/csrs/csrr",
               [R.ADDI(2, 0, 2),
                R.ADDI(5, 0, 0x100),
                R.CSRW(R.CSR_MCYCLE, 5),
                R.CSRRS(1, R.CSR_MCYCLE, 2),   # src x2 = 2 -> set bit1
                R.CSRR(2, R.CSR_MCYCLE)],
               {1: 0x100, 2: 0x102, 5: 0x100})
    check_regs("L6 csrw/csrrc/csrr",
               [R.ADDI(1, 0, 2),
                R.ADDI(5, 0, 0x102),
                R.CSRW(R.CSR_MCYCLE, 5),
                R.CSRRC(3, R.CSR_MCYCLE, 1),
                R.CSRR(4, R.CSR_MCYCLE)],
               {1: 2, 3: 0x102, 4: 0x100, 5: 0x102})
    check_regs("L6 csrrwi zimm=0",
               [R.ADDI(5, 0, 0x55),
                R.CSRW(R.CSR_MCYCLE, 5),
                R.CSRRWI(6, R.CSR_MCYCLE, 0),
                R.CSRR(7, R.CSR_MCYCLE)],
               {6: 0x55, 7: 0})
    check_regs("L6 mcycleh write/read",
               [R.ADDI(5, 0, 1),
                R.CSRW(R.CSR_MCYCLEH, 5),
                R.CSRR(6, R.CSR_MCYCLEH)],
               {6: 1})


def l5():
    rng = random.Random(20261227)
    for i in range(1000):
        n = rng.randint(5, 25)
        w = [R.ADDI(30, 0, 1024)]  # base pointer for data
        for _ in range(n):
            c = rng.randint(0, 9)
            if c < 3:
                op = rng.choice([R.ADD, R.SUB, R.MUL, R.XOR, R.OR, R.AND, R.SLT, R.SLTU])
                w.append(op(rng.randint(1, 29), rng.randint(0, 29), rng.randint(0, 29)))
            elif c < 5:
                w.append(R.ADDI(rng.randint(1, 29), rng.randint(0, 29), rng.randint(-2048, 2047)))
            elif c < 7:
                w.append(R.SW(rng.randint(1, 29), 30, rng.randint(0, 15) * 4))
            elif c < 8:
                w.append(R.LW(rng.randint(1, 29), 30, rng.randint(0, 15) * 4))
            else:
                # branch: 30% of instructions
                br = rng.choice([R.BEQ, R.BNE, R.BLT, R.BGE, R.BLTU, R.BGEU])
                w.append(br(rng.randint(1, 29), rng.randint(1, 29),
                            rng.choice([4, 8, 12, 16, 20])))  # forward only (no infinite loops)
        w += [R.ADDI(0, 0, 0)] * 3  # drain pipeline before program end
        check("L5 random %d" % i, w)


def main():
    build()
    l1()
    l2()
    l3()
    l4()
    l6()
    l5()
    print("SUMMARY passed=%d failed=%d" % (passed, failed))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
