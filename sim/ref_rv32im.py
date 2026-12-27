"""Independent RV32IM reference model, written from the RISC-V ISA (not the RTL).

Semantics: in-order architectural interpreter. For each executed instruction,
using current register values, compute rd result and update state. Memory is
byte-addressable. Halt when an instruction's next PC equals its own PC
(self-loop), or after max_steps.

Produces:
  trace: list of (rd, value) register writes in execution order (rd != 0)
  regs : final register values (list of 32)
  mem  : final memory words (dict word_index -> uint32)
  events: list of (pc, mnemonic, rd, value)
"""

MASK = 0xFFFFFFFF


def u32(x):
    return x & MASK


def s32(x):
    x &= MASK
    return x - (1 << 32) if x & 0x80000000 else x


def sext(x, bits):
    m = 1 << (bits - 1)
    x &= (1 << bits) - 1
    return (x ^ m) - m


# ---------------- Instruction encoders ----------------
def _r(opcode, rd, funct3, rs1, rs2, funct7):
    return ((funct7 & 0x7F) << 25) | ((rs2 & 0x1F) << 20) | ((rs1 & 0x1F) << 15) \
        | ((funct3 & 0x7) << 12) | ((rd & 0x1F) << 7) | (opcode & 0x7F)


def _i(opcode, rd, funct3, rs1, imm):
    return ((imm & 0xFFF) << 20) | ((rs1 & 0x1F) << 15) \
        | ((funct3 & 0x7) << 12) | ((rd & 0x1F) << 7) | (opcode & 0x7F)


def _s(opcode, funct3, rs1, rs2, imm):
    imm &= 0xFFF
    return (((imm >> 5) & 0x7F) << 25) | ((rs2 & 0x1F) << 20) | ((rs1 & 0x1F) << 15) \
        | ((funct3 & 0x7) << 12) | ((imm & 0x1F) << 7) | (opcode & 0x7F)


def _b(opcode, funct3, rs1, rs2, imm):
    imm &= 0x1FFF
    b12 = (imm >> 12) & 1
    b11 = (imm >> 11) & 1
    b10_5 = (imm >> 5) & 0x3F
    b4_1 = (imm >> 1) & 0xF
    return (b12 << 31) | (b10_5 << 25) | ((rs2 & 0x1F) << 20) | ((rs1 & 0x1F) << 15) \
        | ((funct3 & 0x7) << 12) | (b4_1 << 8) | (b11 << 7) | (opcode & 0x7F)


def _u(opcode, rd, imm20):
    return ((imm20 & 0xFFFFF) << 12) | ((rd & 0x1F) << 7) | (opcode & 0x7F)


def _j(opcode, rd, imm):
    imm &= 0x1FFFFF
    b20 = (imm >> 20) & 1
    b10_1 = (imm >> 1) & 0x3FF
    b11 = (imm >> 11) & 1
    b19_12 = (imm >> 12) & 0xFF
    return (b20 << 31) | (b10_1 << 21) | (b11 << 20) | (b19_12 << 12) \
        | ((rd & 0x1F) << 7) | (opcode & 0x7F)


def ADDI(rd, rs1, imm): return _i(0x13, rd, 0, rs1, imm)
def SLTI(rd, rs1, imm): return _i(0x13, rd, 2, rs1, imm)
def SLTIU(rd, rs1, imm): return _i(0x13, rd, 3, rs1, imm)
def XORI(rd, rs1, imm): return _i(0x13, rd, 4, rs1, imm)
def ORI(rd, rs1, imm): return _i(0x13, rd, 6, rs1, imm)
def ANDI(rd, rs1, imm): return _i(0x13, rd, 7, rs1, imm)
def SLLI(rd, rs1, sh): return _i(0x13, rd, 1, rs1, sh & 0x1F)
def SRLI(rd, rs1, sh): return _i(0x13, rd, 5, rs1, sh & 0x1F)
def SRAI(rd, rs1, sh): return _i(0x13, rd, 5, rs1, (0x20 << 5) | (sh & 0x1F))

def ADD(rd, rs1, rs2): return _r(0x33, rd, 0, rs1, rs2, 0x00)
def SUB(rd, rs1, rs2): return _r(0x33, rd, 0, rs1, rs2, 0x20)
def SLL(rd, rs1, rs2): return _r(0x33, rd, 1, rs1, rs2, 0x00)
def SLT(rd, rs1, rs2): return _r(0x33, rd, 2, rs1, rs2, 0x00)
def SLTU(rd, rs1, rs2): return _r(0x33, rd, 3, rs1, rs2, 0x00)
def XOR(rd, rs1, rs2): return _r(0x33, rd, 4, rs1, rs2, 0x00)
def SRL(rd, rs1, rs2): return _r(0x33, rd, 5, rs1, rs2, 0x00)
def SRA(rd, rs1, rs2): return _r(0x33, rd, 5, rs1, rs2, 0x20)
def OR(rd, rs1, rs2): return _r(0x33, rd, 6, rs1, rs2, 0x00)
def AND(rd, rs1, rs2): return _r(0x33, rd, 7, rs1, rs2, 0x00)
def MUL(rd, rs1, rs2): return _r(0x33, rd, 0, rs1, rs2, 0x01)
def MULH(rd, rs1, rs2): return _r(0x33, rd, 1, rs1, rs2, 0x01)
def MULHSU(rd, rs1, rs2): return _r(0x33, rd, 2, rs1, rs2, 0x01)
def MULHU(rd, rs1, rs2): return _r(0x33, rd, 3, rs1, rs2, 0x01)
def DIV(rd, rs1, rs2): return _r(0x33, rd, 4, rs1, rs2, 0x01)
def DIVU(rd, rs1, rs2): return _r(0x33, rd, 5, rs1, rs2, 0x01)
def REM(rd, rs1, rs2): return _r(0x33, rd, 6, rs1, rs2, 0x01)
def REMU(rd, rs1, rs2): return _r(0x33, rd, 7, rs1, rs2, 0x01)

def LUI(rd, imm20): return _u(0x37, rd, imm20)
def AUIPC(rd, imm20): return _u(0x17, rd, imm20)

def LB(rd, rs1, imm): return _i(0x03, rd, 0, rs1, imm)
def LH(rd, rs1, imm): return _i(0x03, rd, 1, rs1, imm)
def LW(rd, rs1, imm): return _i(0x03, rd, 2, rs1, imm)
def LBU(rd, rs1, imm): return _i(0x03, rd, 4, rs1, imm)
def LHU(rd, rs1, imm): return _i(0x03, rd, 5, rs1, imm)

def SB(rs2, rs1, imm): return _s(0x23, 0, rs1, rs2, imm)
def SH(rs2, rs1, imm): return _s(0x23, 1, rs1, rs2, imm)
def SW(rs2, rs1, imm): return _s(0x23, 2, rs1, rs2, imm)

def BEQ(rs1, rs2, imm): return _b(0x63, 0, rs1, rs2, imm)
def BNE(rs1, rs2, imm): return _b(0x63, 1, rs1, rs2, imm)
def BLT(rs1, rs2, imm): return _b(0x63, 4, rs1, rs2, imm)
def BGE(rs1, rs2, imm): return _b(0x63, 5, rs1, rs2, imm)
def BLTU(rs1, rs2, imm): return _b(0x63, 6, rs1, rs2, imm)
def BGEU(rs1, rs2, imm): return _b(0x63, 7, rs1, rs2, imm)

def JAL(rd, imm): return _j(0x6F, rd, imm)
def JALR(rd, rs1, imm): return _i(0x67, rd, 0, rs1, imm)

# CSR (Zicsr): csr is the 12-bit CSR address.
CSR_MCYCLE   = 0xB00
CSR_MCYCLEH  = 0xB80
CSR_MINSTRET = 0xB02
CSR_MINSTRETH= 0xB82
def CSRRW(rd, csr, rs1): return _i(0x73, rd, 1, rs1, csr)
def CSRRS(rd, csr, rs1): return _i(0x73, rd, 2, rs1, csr)
def CSRRC(rd, csr, rs1): return _i(0x73, rd, 3, rs1, csr)
def CSRRWI(rd, csr, zimm): return _i(0x73, rd, 5, zimm & 0x1F, csr)
def CSRRSI(rd, csr, zimm): return _i(0x73, rd, 6, zimm & 0x1F, csr)
def CSRRCI(rd, csr, zimm): return _i(0x73, rd, 7, zimm & 0x1F, csr)
def CSRR(rd, csr): return CSRRS(rd, csr, 0)
def CSRW(csr, rs1): return CSRRW(0, csr, rs1)


# ---------------- Reference interpreter ----------------
def simulate(prog_words, max_steps=20000):
    """prog_words: list of 32-bit instruction words loaded at byte addr 0."""
    imem = {}
    for i, w in enumerate(prog_words):
        imem[i * 4] = u32(w)
    regs = [0] * 32
    mem = {}  # byte addr -> byte
    # Unified memory: program words are visible to loads, as in the testbench.
    for a in range(len(prog_words) * 4):
        mem[a] = (u32(prog_words[a // 4]) >> (8 * (a % 4))) & 0xFF

    def rd_byte(a):
        return mem.get(a & ~3, 0) if False else mem.get(a & ~3, 0)

    def mem_byte(a):
        return mem.get(a - (a % 4) + (a % 4), 0)

    def load_word(addr):
        w = 0
        for k in range(4):
            w |= (mem.get(addr + k, 0) & 0xFF) << (8 * k)
        return u32(w)

    def store_word(addr, val, size):
        if size == 0:
            mem[addr] = val & 0xFF
        elif size == 1:
            mem[addr] = val & 0xFF
            mem[addr + 1] = (val >> 8) & 0xFF
        else:
            for k in range(4):
                mem[addr + k] = (val >> (8 * k)) & 0xFF

    def mem_read(addr, size, unsigned):
        if size == 0:
            b = load_word(addr) >> (8 * (addr % 4)) & 0xFF if False else 0
            b = (load_word(addr & ~3) >> (8 * (addr & 3))) & 0xFF
            return b if unsigned else sext(b, 8) & MASK
        if size == 1:
            h = (load_word(addr & ~3) >> (8 * (addr & 3))) & 0xFFFF
            return h if unsigned else sext(h, 16) & MASK
        if size == 2:
            return load_word(addr)
        return 0

    # simpler unaligned-safe read helpers
    def rd_bytes(addr, n):
        v = 0
        for k in range(n):
            v |= (mem.get(addr + k, 0) & 0xFF) << (8 * k)
        return v

    pc = 0
    trace = []
    events = []
    for step in range(max_steps):
        if pc not in imem:
            # fetch out of program: treat as halt
            break
        instr = imem[pc]
        opcode = instr & 0x7F
        rd = (instr >> 7) & 0x1F
        funct3 = (instr >> 12) & 0x7
        rs1 = (instr >> 15) & 0x1F
        rs2 = (instr >> 20) & 0x1F
        funct7 = (instr >> 25) & 0x7F
        a = s32(regs[rs1])
        b = s32(regs[rs2])
        ua = regs[rs1]
        ub = regs[rs2]
        imm_i = sext((instr >> 20) & 0xFFF, 12)
        imm_s = sext((((instr >> 25) & 0x7F) << 5) | ((instr >> 7) & 0x1F), 12)
        imm_b = sext((((instr >> 31) & 1) << 12) | (((instr >> 7) & 1) << 11)
                     | (((instr >> 25) & 0x3F) << 5) | (((instr >> 8) & 0xF) << 1), 13)
        imm_u = (instr & 0xFFFFF000)
        imm_j = sext((((instr >> 31) & 1) << 20) | (((instr >> 12) & 0xFF) << 12)
                     | (((instr >> 20) & 1) << 11) | (((instr >> 21) & 0x3FF) << 1), 21)

        next_pc = pc + 4
        wr = None  # (rd, value)

        if opcode == 0x13:  # OP-IMM
            if funct3 == 0:
                r = u32(ua + imm_i)
            elif funct3 == 2:
                r = 1 if s32(ua) < imm_i else 0
            elif funct3 == 3:
                r = 1 if ua < u32(imm_i) else 0
            elif funct3 == 4:
                r = u32(ua ^ u32(imm_i))
            elif funct3 == 6:
                r = u32(ua | u32(imm_i))
            elif funct3 == 7:
                r = u32(ua & u32(imm_i))
            elif funct3 == 1:
                r = u32(ua << (imm_i & 0x1F))
            elif funct3 == 5:
                if funct7 == 0x20:
                    r = u32(s32(ua) >> (imm_i & 0x1F))
                else:
                    r = u32(ua >> (imm_i & 0x1F))
            else:
                r = 0
            wr = (rd, r)
            events.append((pc, "OP-IMM", rd, r))
        elif opcode == 0x33:  # OP
            if funct7 == 0x01:
                if funct3 == 0:
                    r = u32(s32(ua) * s32(ub))
                elif funct3 == 1:
                    r = u32((s32(ua) * s32(ub)) >> 32)
                elif funct3 == 2:
                    r = u32((s32(ua) * ub) >> 32)
                elif funct3 == 3:
                    r = u32((ua * ub) >> 32)
                elif funct3 == 4:
                    r = 0xFFFFFFFF if ub == 0 else (0x80000000 if (s32(ua) == -2**31 and s32(ub) == -1) else u32(int(s32(ua) / s32(ub)) if s32(ub) != 0 else -1))
                elif funct3 == 5:
                    r = 0xFFFFFFFF if ub == 0 else u32(ua // ub)
                elif funct3 == 6:
                    if ub == 0:
                        r = ua
                    else:
                        q = int(s32(ua) / s32(ub)) if s32(ub) != 0 else 0
                        r = u32(s32(ua) - q * s32(ub))
                elif funct3 == 7:
                    r = ua if ub == 0 else u32(ua % ub)
                else:
                    r = 0
            elif funct3 == 0:
                r = u32(ua - ub) if funct7 == 0x20 else u32(ua + ub)
            elif funct3 == 1:
                r = u32(ua << (ub & 0x1F))
            elif funct3 == 2:
                r = 1 if s32(ua) < s32(ub) else 0
            elif funct3 == 3:
                r = 1 if ua < ub else 0
            elif funct3 == 4:
                r = u32(ua ^ ub)
            elif funct3 == 5:
                r = u32(s32(ua) >> (ub & 0x1F)) if funct7 == 0x20 else u32(ua >> (ub & 0x1F))
            elif funct3 == 6:
                r = u32(ua | ub)
            elif funct3 == 7:
                r = u32(ua & ub)
            else:
                r = 0
            wr = (rd, r)
            events.append((pc, "OP", rd, r))
        elif opcode == 0x03:  # LOAD
            addr = u32(ua + imm_i)
            if funct3 == 0:
                r = sext(rd_bytes(addr, 1), 8) & MASK
            elif funct3 == 1:
                r = sext(rd_bytes(addr, 2), 16) & MASK
            elif funct3 == 2:
                r = rd_bytes(addr, 4)
            elif funct3 == 4:
                r = rd_bytes(addr, 1)
            elif funct3 == 5:
                r = rd_bytes(addr, 2)
            else:
                r = 0
            wr = (rd, r)
            events.append((pc, "LOAD", rd, r))
        elif opcode == 0x23:  # STORE
            addr = u32(ua + imm_s)
            if funct3 == 0:
                store_word(addr, ub, 0)
            elif funct3 == 1:
                store_word(addr, ub, 1)
            elif funct3 == 2:
                store_word(addr, ub, 2)
            events.append((pc, "STORE", 0, 0))
        elif opcode == 0x63:  # BRANCH
            taken = False
            if funct3 == 0:
                taken = ua == ub
            elif funct3 == 1:
                taken = ua != ub
            elif funct3 == 4:
                taken = s32(ua) < s32(ub)
            elif funct3 == 5:
                taken = s32(ua) >= s32(ub)
            elif funct3 == 6:
                taken = ua < ub
            elif funct3 == 7:
                taken = ua >= ub
            if taken:
                next_pc = u32(pc + imm_b)
            events.append((pc, "BRANCH", 0, 0))
        elif opcode == 0x6F:  # JAL
            wr = (rd, u32(pc + 4))
            next_pc = u32(pc + imm_j)
            events.append((pc, "JAL", rd, u32(pc + 4)))
        elif opcode == 0x67:  # JALR
            wr = (rd, u32(pc + 4))
            next_pc = u32(ua + imm_i) & ~1
            events.append((pc, "JALR", rd, u32(pc + 4)))
        elif opcode == 0x37:  # LUI
            r = imm_u
            wr = (rd, r)
            events.append((pc, "LUI", rd, r))
        elif opcode == 0x17:  # AUIPC
            r = u32(pc + imm_u)
            wr = (rd, r)
            events.append((pc, "AUIPC", rd, r))
        else:
            events.append((pc, "ILLEGAL", 0, 0))

        if wr is not None and wr[0] != 0:
            regs[wr[0]] = u32(wr[1])
            trace.append((wr[0], u32(wr[1])))
        regs[0] = 0
        if next_pc == pc:
            break
        pc = next_pc

    mem_words = {}
    for a, v in mem.items():
        wi = a // 4
        mem_words[wi] = mem_words.get(wi, 0) | ((v & 0xFF) << (8 * (a % 4)))
    return {
        "trace": trace,
        "regs": regs,
        "mem": mem_words,
        "events": events,
    }
