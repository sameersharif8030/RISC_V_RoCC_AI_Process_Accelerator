// rv32im_core.sv — Minimal in-order RV32IM core with RoCC custom-0 port.
//
// Pipeline: 3 stages (IF/ID/EX+MEM/WB combined). Single-issue, no branch
// prediction (branch resolved in EX, 1-cycle penalty on taken branches),
// no data forwarding (1-cycle stall on load-use RAW hazard).
//
// Custom-0 (opcode 0x0B) instructions are issued to the RoCC accelerator
// through rocc_cmd_valid/rocc_cmd_ready. The core stalls until ready.
//
// Registers: x0 hardwired to 0. 32 x 32-bit GPRs.
//
// CSRs: mcycle (csr 0xB00), minstret (0xB02). Readable via CSRR.
//   mcycle increments every cycle. minstret increments every retired instruction.
//
// Memory: separate instruction and data interfaces to a unified memory.
// Byte-addressable, word aligned loads/stores. Supports LB, LH, LW, LBU, LHU,
// SB, SH, SW.
//
// RV32IM base + mul/div. CUSTOM-0 (opcode 0x0B) -> RoCC.
//
// Synchronous active-high reset. Single clock.
module rv32im_core #(
    parameter int XLEN = 32
) (
    input  logic                   clk,
    input  logic                   reset,   // active high

    // ---------------- Instruction memory (host fetch) ----------------
    output logic [XLEN-1:0]        imem_addr,
    output logic [XLEN-1:0]        pc,   // observability for testbench
    input  logic [XLEN-1:0]        imem_rdata,
    input  logic                   imem_ready,

    // ---------------- Data memory (host load/store) ----------------
    output logic                   dmem_req_valid,
    input  logic                   dmem_req_ready,
    output logic [XLEN-1:0]        dmem_req_addr,
    output logic                   dmem_req_wen,
    output logic [XLEN-1:0]        dmem_req_wdata,
    output logic [1:0]             dmem_req_size,   // 0=byte,1=half,2=word
    input  logic                   dmem_resp_valid,
    input  logic [XLEN-1:0]        dmem_resp_rdata,

    // ---------------- RoCC custom-0 command (host -> accel) -------------
    output logic                   rocc_cmd_valid,
    input  logic                   rocc_cmd_ready,
    output logic [6:0]             rocc_cmd_funct7,
    output logic                   rocc_cmd_xd,
    output logic                   rocc_cmd_xs1,
    output logic                   rocc_cmd_xs2,
    output logic [XLEN-1:0]        rocc_cmd_rs1,
    output logic [XLEN-1:0]        rocc_cmd_rs2,
    output logic [4:0]             rocc_cmd_rd,

    // observability
    output logic [XLEN-1:0]        top_ex_alu_out,
    output logic [4:0]             top_ex_rd,
    output logic                   top_ex_valid,
    output logic [4:0]             top_ex_rs1,
    output logic [4:0]             top_ex_rs2,
    output logic [XLEN-1:0]        top_ex_rs1_val,
    output logic [XLEN-1:0]        top_ex_rs2_val,
    output logic [XLEN-1:0]        top_alu_a,
    output logic [XLEN-1:0]        top_alu_b,
    output logic [XLEN-1:0]        top_alu_sum,
    output logic                   top_mem_rd_we,
    output logic [4:0]             top_mem_rd_addr,
    output logic [XLEN-1:0]        top_mem_rd_val,
    // ALU direct writeback observability (fires same cycle as load/RoCC writeback)
    output logic                   top_ex_wb_we,
    output logic [4:0]             top_ex_wb_rd,
    output logic [XLEN-1:0]        top_ex_wb_val,
    output logic [6:0]             top_ex_opcode,
    output logic [31:0]            top_id_instr,
    output logic [31:0]            top_ex_instr,
    input  logic                   rocc_resp_valid,
    output logic                   rocc_resp_ready,
    input  logic [4:0]             rocc_resp_rd,
    input  logic [XLEN-1:0]        rocc_resp_data
);

    // ---------------- Program counter ----------------
    logic [XLEN-1:0] pc_next;

    // ---------------- IF stage ----------------
    logic [XLEN-1:0] if_instr;
    logic            if_valid;

    // ---------------- ID stage ----------------
    logic [XLEN-1:0] id_instr, id_pc;
    logic            id_valid;

    // ---------------- Decode fields ----------------
    logic [6:0]  opcode;
    logic [4:0]  rd, rs1, rs2;
    logic [2:0]  funct3;
    logic [6:0]  funct7;
    logic [11:0] i_imm;
    logic [11:0] s_imm;
    logic [12:0] sb_imm;
    logic [20:0] uj_imm;
    logic [19:0] u_imm;

    logic [XLEN-1:0] imm_i, imm_s, imm_sb, imm_uj, imm_u;

    logic [XLEN-1:0] rs1_val, rs2_val;
    logic [XLEN-1:0] regfile [31:0];

    logic is_custom0, is_op_imm, is_load, is_store, is_branch, is_jal, is_jalr;
    logic is_auipc, is_lui, is_csr;

    // ---------------- EX stage ----------------
    logic [XLEN-1:0] ex_pc, ex_rs1_val, ex_rs2_val, ex_imm;
    logic [4:0]      ex_rd;
    logic [4:0]      ex_rs1, ex_rs2;
    logic [2:0]      ex_funct3;
    logic [6:0]      ex_funct7, ex_opcode;
    logic [11:0]     ex_csr_addr;
    logic            ex_valid;
    logic            ex_is_branch, ex_is_jal, ex_is_jalr, ex_is_csr;
    logic [XLEN-1:0] ex_alu_out;
    logic            ex_branch_taken;
    logic [XLEN-1:0] ex_branch_target;
    logic            ex_ctrl_flow;    // 1 if EX is a taken branch/jal/jalr
    logic [XLEN-1:0] ex_ctrl_target;  // target pc

    // ---------------- MEM/WB ----------------
    logic [4:0]      pend_rd;
    logic [2:0]      pend_funct3;
    logic            load_resp_valid;
    logic            mem_store_stall;
    // Last register written by ALU direct writeback; suppresses a load/RoCC
    // response that targets the same register one cycle later (ALU is newer).
    logic [4:0]      last_alu_wb_rd;
    logic            last_alu_wb_we;

    // Combinational load response value (sign/zero-extend byte/half/word).
    logic [XLEN-1:0] load_resp_val;

    // CSRs (64-bit counters; low/high halves readable via CSRRS/CSRRW)
    logic [63:0] mcycle, minstret;
    logic [XLEN-1:0] csr_rdata, csr_src, csr_new_val;
    logic            csr_we;

    // Pipeline stall: load-use hazard (ID load follows EX load) blocks IF/ID.
    logic stall_ifid;
    // Pipeline squash: control-flow change in EX flushes IF/ID.
    logic squash_ifid;

    // RoCC custom-0 handshake: hold EX/IF/ID until the accelerator accepts the
    // command and returns its response. This prevents dropped commands when
    // the accelerator is busy and guarantees the response is written back
    // before any dependent instruction executes.
    logic [1:0] rocc_state;      // 0 = issue, 1 = wait response
    logic       custom_complete;
    logic       custom_stall;

    // PC of instruction currently being fetched
    logic [XLEN-1:0] if_pc;

    // ---------------- PC update ----------------
    always_comb begin
        pc_next = pc + 32'd4;
        if (reset)
            pc_next = '0;
        else if (imem_ready && !stall_ifid) begin
            if (ex_valid && ex_ctrl_flow)
                pc_next = ex_ctrl_target;
        end
    end

    always_ff @(posedge clk) begin
        if (reset)
            pc <= '0;
        else if (imem_ready && !stall_ifid)
            pc <= pc_next;
    end

    // ---------------- IF ----------------
    always_ff @(posedge clk) begin
        if (reset) begin
            if_instr <= '0; if_valid <= 1'b0; if_pc <= '0;
        end else if (imem_ready && !stall_ifid) begin
            if (ex_valid && ex_ctrl_flow) begin
                // Control flow resolved in EX: the instruction at the old pc
                // is wrong-path; flush IF so target is fetched next cycle.
                if_instr <= '0;
                if_valid <= 1'b0;
                if_pc    <= '0;
            end else begin
                if_instr <= imem_rdata;
                if_pc    <= pc;
                if_valid <= 1'b1;
            end
        end
    end

    assign imem_addr = pc;

    // ---------------- IF -> ID ----------------
    always_ff @(posedge clk) begin
        if (reset) begin
            id_instr <= '0; id_pc <= '0; id_valid <= 1'b0;
        end else if (!stall_ifid) begin
            id_instr <= squash_ifid ? 32'h00000013 : if_instr;  // nop on squash
            id_pc    <= if_pc;
            id_valid <= if_valid && imem_ready && !squash_ifid;
        end
    end

    // ---------------- Decode ----------------
    assign opcode = id_instr[6:0];
    assign rd     = id_instr[11:7];
    assign funct3 = id_instr[14:12];
    assign rs1    = id_instr[19:15];
    assign rs2    = id_instr[24:20];
    assign funct7 = id_instr[31:25];
    assign i_imm  = id_instr[31:20];
    assign s_imm  = {id_instr[31:25], id_instr[11:7]};
    assign sb_imm = {id_instr[31], id_instr[7], id_instr[30:25], id_instr[11:8], 1'b0};
    assign uj_imm = {id_instr[31], id_instr[19:12], id_instr[20], id_instr[30:21], 1'b0};
    assign u_imm  = id_instr[31:12];

    assign imm_i  = {{20{i_imm[11]}}, i_imm};
    assign imm_s  = {{20{s_imm[11]}}, s_imm};
    assign imm_sb = {{19{sb_imm[12]}}, sb_imm};
    assign imm_uj = {{11{uj_imm[20]}}, uj_imm};
    assign imm_u  = {u_imm, 12'b0};

    assign is_custom0 = (opcode == 7'b0001011);      // 0x0B (ID stage)
    logic ex_is_custom0;
    assign ex_is_custom0 = (ex_opcode == 7'b0001011); // 0x0B (EX stage)
    assign is_op_imm  = (opcode == 7'b0010011);      // 0x13
    assign is_load    = (opcode == 7'b0000011);
    assign is_store   = (opcode == 7'b0100011);
    assign is_branch  = (opcode == 7'b1100011);
    assign is_jal     = (opcode == 7'b1101111);
    assign is_jalr    = (opcode == 7'b1100111);
    assign is_auipc   = (opcode == 7'b0010111);
    assign is_lui     = (opcode == 7'b0110111);
    // CSR instructions (SYSTEM opcode, funct3 001/010/011/101/110/111).
    assign is_csr     = (opcode == 7'b1110011) &&
                        (funct3 == 3'b001 || funct3 == 3'b010 || funct3 == 3'b011 ||
                         funct3 == 3'b101 || funct3 == 3'b110 || funct3 == 3'b111);

    // ---------------- Register read ----------------
    always_comb begin
        rs1_val = (rs1 == 5'd0) ? '0 : regfile[rs1];
        rs2_val = (rs2 == 5'd0) ? '0 : regfile[rs2];
        // Forward ALU direct writeback (newest instruction).
        if (ex_valid && !ex_is_load && !ex_is_store && !ex_is_branch && !ex_is_custom0 && ex_rd != 5'd0) begin
            if (ex_rd == rs1 && rs1 != 5'd0) rs1_val = ex_alu_out;
            if (ex_rd == rs2 && rs2 != 5'd0) rs2_val = ex_alu_out;
        end
        // Forward load response (older instruction) if no ALU conflict.
        if (load_resp_valid && pend_rd != 5'd0) begin
            if (!(ex_valid && !ex_is_load && !ex_is_store && !ex_is_branch && !ex_is_custom0 && ex_rd != 5'd0 && ex_rd == rs1) &&
                pend_rd == rs1 && rs1 != 5'd0) rs1_val = load_resp_val;
            if (!(ex_valid && !ex_is_load && !ex_is_store && !ex_is_branch && !ex_is_custom0 && ex_rd != 5'd0 && ex_rd == rs2) &&
                pend_rd == rs2 && rs2 != 5'd0) rs2_val = load_resp_val;
        end
        // Forward RoCC response (older instruction) if no ALU/load conflict.
        if (rocc_resp_valid && rocc_resp_rd != 5'd0) begin
            if (!(ex_valid && !ex_is_load && !ex_is_store && !ex_is_branch && !ex_is_custom0 && ex_rd != 5'd0 && ex_rd == rs1) &&
                !(load_resp_valid && pend_rd != 5'd0 && pend_rd == rs1) &&
                rocc_resp_rd == rs1 && rs1 != 5'd0) rs1_val = rocc_resp_data;
            if (!(ex_valid && !ex_is_load && !ex_is_store && !ex_is_branch && !ex_is_custom0 && ex_rd != 5'd0 && ex_rd == rs2) &&
                !(load_resp_valid && pend_rd != 5'd0 && pend_rd == rs2) &&
                rocc_resp_rd == rs2 && rs2 != 5'd0) rs2_val = rocc_resp_data;
        end
    end

    // ---------------- ID -> EX ----------------
    logic [XLEN-1:0] ex_imm_next;
    always_comb begin
        if (is_lui || is_auipc)       ex_imm_next = imm_u;
        else if (is_op_imm)           ex_imm_next = imm_i;
        else if (is_load || is_jalr)  ex_imm_next = imm_i;
        else if (is_store)            ex_imm_next = imm_s;
        else if (is_branch)           ex_imm_next = imm_sb;
        else if (is_jal)              ex_imm_next = imm_uj;
        else if (is_custom0)          ex_imm_next = imm_i;
        else                          ex_imm_next = '0;
    end

    always_ff @(posedge clk) begin
        if (reset) begin
            ex_pc      <= '0; ex_rs1_val <= '0; ex_rs2_val <= '0;
            ex_rs1     <= '0; ex_rs2     <= '0;
            ex_imm     <= '0; ex_rd    <= '0; ex_funct3  <= '0;
            ex_funct7  <= '0; ex_opcode<= '0; ex_valid   <= 1'b0;
            ex_csr_addr <= '0;
            ex_is_branch <= 1'b0; ex_is_jal <= 1'b0; ex_is_jalr <= 1'b0;
            ex_is_csr    <= 1'b0;
        end else if (squash_ifid) begin
            // Wrong-path instruction in ID: insert a bubble into EX.
            ex_pc      <= '0; ex_rs1_val <= '0; ex_rs2_val <= '0;
            ex_rs1     <= '0; ex_rs2     <= '0;
            ex_imm     <= '0; ex_rd    <= '0; ex_funct3  <= '0;
            ex_funct7  <= '0; ex_opcode<= '0; ex_valid   <= 1'b0;
            ex_csr_addr <= '0;
            ex_is_branch <= 1'b0; ex_is_jal <= 1'b0; ex_is_jalr <= 1'b0;
            ex_is_csr    <= 1'b0;
        end else if (!stall_ifid) begin
            ex_pc     <= id_pc;
            ex_rs1_val<= rs1_val;
            ex_rs2_val<= rs2_val;
            ex_rs1    <= rs1;
            ex_rs2    <= rs2;
            ex_imm    <= ex_imm_next;
            ex_rd     <= rd;
            ex_funct3 <= funct3;
            ex_funct7 <= funct7;
            ex_opcode <= opcode;
            ex_valid  <= id_valid;
            ex_csr_addr <= id_instr[31:20];
            ex_is_branch <= is_branch;
            ex_is_jal    <= is_jal;
            ex_is_jalr   <= is_jalr;
            ex_is_csr    <= is_csr;
        end
    end

    // ---------------- EX: ALU ----------------
    logic [XLEN-1:0] alu_b;
    logic [XLEN-1:0] alu_a;
    assign alu_a = ex_rs1_val;
    assign alu_b = (ex_opcode == 7'b0110111 || ex_opcode == 7'b0010111) ? ex_imm :
                   (ex_opcode == 7'b0010011 || ex_opcode == 7'b0000011 ||
                    ex_opcode == 7'b1100111 || ex_opcode == 7'b0001011 ||
                    ex_opcode == 7'b0100011) ? ex_imm : ex_rs2_val;

    logic [XLEN-1:0] alu_sum;
    logic            alu_eq, alu_lt, alu_ltu;
    assign alu_sum = alu_a + alu_b;
    assign alu_eq  = (alu_a == alu_b);
    assign alu_lt  = ($signed(alu_a) < $signed(alu_b));
    assign alu_ltu = (alu_a < alu_b);

    /* verilator lint_off UNUSEDSIGNAL */
    logic signed [63:0] mul64;
    /* verilator lint_on UNUSEDSIGNAL */

    always_comb begin
        ex_alu_out = '0;
        mul64 = '0;
        // Loads/stores always compute address (ADD); funct3 is a size selector, not an ALU op.
        if (ex_opcode == 7'b0000011 || ex_opcode == 7'b0100011)
            ex_alu_out = alu_sum;
        else
            unique case (ex_funct3)
                3'b000: begin
                    if (ex_opcode == 7'b0110011 && ex_funct7 == 7'b0000000) ex_alu_out = alu_sum;          // ADD
                    else if (ex_opcode == 7'b0110011 && ex_funct7 == 7'b0100000) ex_alu_out = alu_a - alu_b; // SUB
                    else ex_alu_out = alu_sum;                                                            // ADDI
                end
                3'b001: ex_alu_out = alu_a << alu_b[4:0];                                                 // SLL/SLLI
                3'b010: ex_alu_out = alu_lt ? 32'd1 : 32'd0;                                              // SLT/SLTI
                3'b011: ex_alu_out = alu_ltu ? 32'd1 : 32'd0;                                             // SLTU/SLTIU
                3'b100: ex_alu_out = alu_a ^ alu_b;                                                       // XOR/XORI
                3'b101: begin
                    if (ex_funct7 == 7'b0100000) ex_alu_out = $signed(alu_a) >>> alu_b[4:0];   // SRA/SRAI
                    else                         ex_alu_out = alu_a >> alu_b[4:0];        // SRL/SRLI
                end
                3'b110: ex_alu_out = alu_a | alu_b;                                                       // OR/ORI
                3'b111: ex_alu_out = alu_a & alu_b;                                                       // AND/ANDI
                default: ex_alu_out = alu_sum;
            endcase
        // MUL/DIV (RV32IM)
        if (ex_opcode == 7'b0110011 && ex_funct7 == 7'b0000001) begin
            unique case (ex_funct3)
                3'b000: ex_alu_out = alu_a * alu_b;              // MUL
                3'b001: begin mul64 = $signed(alu_a) * $signed(alu_b); ex_alu_out = mul64[63:32]; end // MULH
                3'b010: begin mul64 = $signed(alu_a) * $signed({1'b0, alu_b}); ex_alu_out = mul64[63:32]; end // MULHSU
                3'b011: begin mul64 = alu_a * alu_b; ex_alu_out = mul64[63:32]; end // MULHU
                3'b100: begin // DIV
                    if (alu_b == 0) ex_alu_out = 32'hFFFFFFFF;
                    else if (alu_a == 32'h80000000 && alu_b == 32'hFFFFFFFF) ex_alu_out = 32'h80000000;
                    else ex_alu_out = $signed(alu_a) / $signed(alu_b);
                end
                3'b101: begin // DIVU
                    if (alu_b == 0) ex_alu_out = 32'hFFFFFFFF;
                    else ex_alu_out = alu_a / alu_b;
                end
                3'b110: begin // REM
                    if (alu_b == 0) ex_alu_out = alu_a;
                    else if (alu_a == 32'h80000000 && alu_b == 32'hFFFFFFFF) ex_alu_out = 32'd0;
                    else ex_alu_out = $signed(alu_a) % $signed(alu_b);
                end
                3'b111: begin // REMU
                    if (alu_b == 0) ex_alu_out = alu_a;
                    else ex_alu_out = alu_a % alu_b;
                end
            endcase
        end
        // LUI / AUIPC
        if (ex_opcode == 7'b0110111) ex_alu_out = alu_b;                                              // LUI
        if (ex_opcode == 7'b0010111) ex_alu_out = ex_pc + alu_b;                                     // AUIPC
        // CSR read result (CSRRS/CSRRC/CSRRW return old value)
        if (ex_is_csr) ex_alu_out = csr_rdata;
    end

    // ---------------- CSR decode / old value / write value ----------------
    // Supported: mcycle 0xB00, mcycleh 0xB80, minstret 0xB02, minstreth 0xB82.
    always_comb begin
        unique case (ex_csr_addr)
            12'hB00: csr_rdata = mcycle[31:0];
            12'hB80: csr_rdata = mcycle[63:32];
            12'hB02: csr_rdata = minstret[31:0];
            12'hB82: csr_rdata = minstret[63:32];
            default: csr_rdata = '0;
        endcase
        csr_src = ex_funct3[2] ? {27'b0, ex_rs1} : ex_rs1_val;
        // RW always writes; RS/RC write only when rs1/zimm != 0.
        csr_we = ex_valid && ex_is_csr &&
                 ((ex_funct3[1:0] == 2'b01) || (ex_rs1 != 5'd0));
        unique case (ex_funct3[1:0])
            2'b01:   csr_new_val = csr_src;          // RW
            2'b10:   csr_new_val = csr_rdata | csr_src;  // RS
            2'b11:   csr_new_val = csr_rdata & ~csr_src; // RC
            default: csr_new_val = csr_rdata;
        endcase
    end

    // Branch resolution
    always_comb begin
        ex_branch_taken = 1'b0;
        ex_branch_target = '0;
        ex_ctrl_flow = 1'b0;
        ex_ctrl_target = '0;
        if (ex_valid && ex_is_branch) begin
            unique case (ex_funct3)
                3'b000: ex_branch_taken = alu_eq;                                          // BEQ
                3'b001: ex_branch_taken = !alu_eq;                                         // BNE
                3'b100: ex_branch_taken = alu_lt;                                          // BLT
                3'b101: ex_branch_taken = !alu_lt;                                         // BGE
                3'b110: ex_branch_taken = alu_ltu;                                         // BLTU
                3'b111: ex_branch_taken = !alu_ltu;                                        // BGEU
                default: ex_branch_taken = 1'b0;
            endcase
            ex_branch_target = ex_pc + ex_imm;
            ex_ctrl_flow = ex_branch_taken;
            ex_ctrl_target = ex_branch_target;
        end else if (ex_valid && ex_is_jal) begin
            ex_ctrl_flow = 1'b1;
            ex_ctrl_target = ex_pc + ex_imm;
        end else if (ex_valid && ex_is_jalr) begin
            ex_ctrl_flow = 1'b1;
            ex_ctrl_target = ex_rs1_val + ex_imm;
        end
    end

    // Load-use stall: if EX is a load whose response hasn't returned yet,
    // block IF/ID so only one load is outstanding at a time (keeps pend_rd
    // stable when dmem_resp_valid fires).
    assign custom_complete = (rocc_state == 2'd1) && rocc_resp_valid;
    assign custom_stall    = ex_valid && ex_is_custom0 && !custom_complete;
    assign mem_store_stall = ex_valid && ex_is_store && !dmem_req_ready;
    assign stall_ifid      = (ex_valid && ex_is_load && !load_resp_valid) ||
                             mem_store_stall || custom_stall;
    assign squash_ifid     = ex_valid && ex_ctrl_flow;

    // ---------------- MEM stage: data memory + RoCC response ----------------
    // pend_rd/pend_funct3 latch the load's destination while its response
    // returns one cycle later. All regfile writes happen in the Writeback
    // block below so there is a single, deterministic priority order.
    // last_alu_wb_*: tracks ALU direct writeback to suppress a load/RoCC
    // response targeting the same register one cycle later (ALU is newer).
    // Persists until consumed by a response writeback.
    always_ff @(posedge clk) begin
        if (reset) begin
            pend_rd       <= '0;
            pend_funct3   <= '0;
            last_alu_wb_rd  <= '0;
            last_alu_wb_we  <= 1'b0;
        end else begin
            if (ex_valid && ex_is_load) begin
                pend_rd     <= ex_rd;
                pend_funct3 <= ex_funct3;
            end

            if (ex_valid && !ex_is_load && !ex_is_store && !ex_is_branch && !ex_is_custom0 && (ex_rd != 5'd0)) begin
                last_alu_wb_we <= 1'b1;
                last_alu_wb_rd <= ex_rd;
            end else begin
                last_alu_wb_we <= 1'b0;
            end
        end
    end

    // Combinational load response value (sign/zero-extend byte/half/word).
    always_comb begin
        load_resp_val = dmem_resp_rdata;
        unique case (pend_funct3)
            3'b000: load_resp_val = {{24{dmem_resp_rdata[7]}}, dmem_resp_rdata[7:0]};   // LB
            3'b001: load_resp_val = {{16{dmem_resp_rdata[15]}}, dmem_resp_rdata[15:0]}; // LH
            3'b010: load_resp_val = dmem_resp_rdata;                                    // LW
            3'b100: load_resp_val = {24'b0, dmem_resp_rdata[7:0]};                      // LBU
            3'b101: load_resp_val = {16'b0, dmem_resp_rdata[15:0]};                     // LHU
            default:  load_resp_val = dmem_resp_rdata;
        endcase
    end

    // ---------------- Writeback ----------------
    // Single always_ff block: all regfile writes with deterministic priority:
    //   1. ALU direct writeback (newest instruction) — wins same-reg conflict
    //   2. Load response (older instruction)
    //   3. RoCC response (older instruction)
    // Branches write back nothing; JAL/JALR return address = ex_pc + 4.
    always_ff @(posedge clk) begin
        if (reset) begin
            for (int i = 0; i < 32; i++) regfile[i] <= '0;
        end else begin
            if (ex_valid && !ex_is_load && !ex_is_store && !ex_is_branch && !ex_is_custom0 && ex_rd != 5'd0)
                regfile[ex_rd] <= ex_is_jal || ex_is_jalr ? ex_pc + 32'd4 : ex_alu_out;
            if (load_resp_valid && pend_rd != 5'd0 &&
                !(ex_valid && !ex_is_load && !ex_is_store && !ex_is_branch && !ex_is_custom0 && ex_rd != 5'd0 &&
                  ex_rd == pend_rd) &&
                !(last_alu_wb_we && last_alu_wb_rd == pend_rd))
                regfile[pend_rd] <= load_resp_val;
            if (rocc_resp_valid && rocc_resp_rd != 5'd0 &&
                !(ex_valid && !ex_is_load && !ex_is_store && !ex_is_branch && !ex_is_custom0 && ex_rd != 5'd0 &&
                  ex_rd == rocc_resp_rd) &&
                !(load_resp_valid && pend_rd != 5'd0 && pend_rd == rocc_resp_rd) &&
                !(last_alu_wb_we && last_alu_wb_rd == rocc_resp_rd))
                regfile[rocc_resp_rd] <= rocc_resp_data;
        end
    end

    // ---------------- RoCC command handshake (custom-0) ----------------
    // cmd_valid is asserted while the custom-0 instruction sits in EX until
    // cmd_ready accepts it; then EX waits for the response (one response per
    // accepted command) before retiring.
    assign rocc_cmd_valid  = (rocc_state == 2'd0) && ex_valid && ex_is_custom0;
    assign rocc_cmd_funct7 = ex_funct7;
    assign rocc_cmd_xd     = ex_funct3[2];
    assign rocc_cmd_xs1    = ex_funct3[1];
    assign rocc_cmd_xs2    = ex_funct3[0];
    assign rocc_cmd_rs1    = ex_rs1_val;
    assign rocc_cmd_rs2    = ex_rs2_val;
    assign rocc_cmd_rd     = ex_rd;

    always_ff @(posedge clk) begin
        if (reset) begin
            rocc_state <= 2'd0;
        end else begin
            unique case (rocc_state)
                2'd0: if (rocc_cmd_valid && rocc_cmd_ready) rocc_state <= 2'd1;
                2'd1: if (rocc_resp_valid) rocc_state <= 2'd0;
                default: rocc_state <= 2'd0;
            endcase
        end
    end

    // ---------------- Pipeline observability ----------------
    assign top_ex_alu_out   = ex_alu_out;
    assign top_ex_rd        = ex_rd;
    assign top_ex_valid     = ex_valid;
    assign top_ex_rs1       = ex_rs1;
    assign top_ex_rs2       = ex_rs2;
    assign top_ex_rs1_val   = ex_rs1_val;
    assign top_ex_rs2_val   = ex_rs2_val;
    assign top_alu_a        = alu_a;
    assign top_alu_b        = alu_b;
    assign top_alu_sum      = alu_sum;
    // ---------------- Observability ----------------
    // Compute actual writeback enables (accounting for ALU suppression).
    logic mem_wb_we, ex_wb_we;
    logic [4:0] mem_wb_addr;
    logic [XLEN-1:0] mem_wb_val;
    always_comb begin
        ex_wb_we  = ex_valid && !ex_is_load && !ex_is_store && !ex_is_branch && !ex_is_custom0 && (ex_rd != 5'd0);
        mem_wb_we = 1'b0;
        mem_wb_addr = '0;
        mem_wb_val = '0;
        if (load_resp_valid && pend_rd != 5'd0 &&
            !(ex_wb_we && ex_rd == pend_rd) &&
            !(last_alu_wb_we && last_alu_wb_rd == pend_rd)) begin
            mem_wb_we   = 1'b1;
            mem_wb_addr = pend_rd;
            mem_wb_val  = load_resp_val;
        end else if (rocc_resp_valid && rocc_resp_rd != 5'd0 &&
                     !(ex_wb_we && ex_rd == rocc_resp_rd) &&
                     !(load_resp_valid && pend_rd != 5'd0 && pend_rd == rocc_resp_rd) &&
                     !(last_alu_wb_we && last_alu_wb_rd == rocc_resp_rd)) begin
            mem_wb_we   = 1'b1;
            mem_wb_addr = rocc_resp_rd;
            mem_wb_val  = rocc_resp_data;
        end
        top_mem_rd_we   = mem_wb_we;
        top_mem_rd_addr = mem_wb_addr;
        top_mem_rd_val  = mem_wb_val;
        top_ex_wb_we    = ex_wb_we;
        top_ex_wb_rd    = ex_rd;
        top_ex_wb_val   = (ex_is_jal || ex_is_jalr) ? (ex_pc + 32'd4) : ex_alu_out;
    end

    assign top_ex_opcode    = ex_opcode;
    assign top_id_instr     = id_instr;
    assign top_ex_instr     = {ex_opcode, ex_funct7, ex_rs2, ex_rs1, ex_funct3, ex_rd};

    // RoCC response ready: accept whenever
    assign rocc_resp_ready = 1'b1;

    // ---------------- Data memory ----------------
    logic ex_is_load, ex_is_store;
    logic dmem_outstanding;   // a dmem request is awaiting its response
    always_ff @(posedge clk) begin
        if (reset) begin
            dmem_outstanding <= 1'b0;
        end else begin
            if (dmem_req_valid && dmem_req_ready && ex_is_load)
                dmem_outstanding <= 1'b1;
            if (load_resp_valid)
                dmem_outstanding <= 1'b0;
        end
    end
    assign load_resp_valid = dmem_resp_valid && dmem_outstanding;
    assign ex_is_load  = (ex_opcode == 7'b0000011);
    assign ex_is_store = (ex_opcode == 7'b0100011);
    assign dmem_req_valid  = ex_valid && (ex_is_load || ex_is_store) && !dmem_outstanding;
    assign dmem_req_addr   = alu_sum;
    assign dmem_req_wen    = ex_valid && ex_is_store;
    assign dmem_req_wdata  = ex_rs2_val;
    assign dmem_req_size   = ex_funct3[1:0];

    // ---------------- Cycle / instr counters ----------------
    always_ff @(posedge clk) begin
        if (reset) begin
            mcycle <= '0; minstret <= '0;
        end else begin
            // CSR writes to a counter half take priority over that cycle's increment.
            if (csr_we && ex_csr_addr == 12'hB00)
                mcycle[31:0] <= csr_new_val;
            else if (csr_we && ex_csr_addr == 12'hB80)
                mcycle[63:32] <= csr_new_val;
            else
                mcycle <= mcycle + 64'd1;

            if (csr_we && ex_csr_addr == 12'hB02)
                minstret[31:0] <= csr_new_val;
            else if (csr_we && ex_csr_addr == 12'hB82)
                minstret[63:32] <= csr_new_val;
            else if (ex_valid && !custom_stall)
                minstret <= minstret + 64'd1;
        end
    end

    // Tie off unused input so no UNUSEDSIGNAL warning.
    logic _unused;
    assign _unused = dmem_req_ready;

endmodule
