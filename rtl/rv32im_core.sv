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
    output logic [2:0]             rocc_cmd_funct3,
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
    logic is_auipc, is_lui;

    // ---------------- EX stage ----------------
    logic [XLEN-1:0] ex_pc, ex_rs1_val, ex_rs2_val, ex_imm;
    logic [4:0]      ex_rd;
    logic [4:0]      ex_rs1, ex_rs2;
    logic [2:0]      ex_funct3;
    logic [6:0]      ex_funct7, ex_opcode;
    logic            ex_valid;
    logic            ex_is_branch, ex_is_jal, ex_is_jalr;
    logic [XLEN-1:0] ex_alu_out;
    logic            ex_branch_taken;
    logic [XLEN-1:0] ex_branch_target;
    logic            ex_ctrl_flow;    // 1 if EX is a taken branch/jal/jalr
    logic [XLEN-1:0] ex_ctrl_target;  // target pc

    // ---------------- MEM/WB ----------------
    logic [XLEN-1:0] mem_rd_val;
    logic [4:0]      mem_rd_addr;
    logic            mem_rd_we;

    // CSRs
    logic [XLEN-1:0] mcycle, minstret;

    // Pipeline stall: load-use hazard (ID load follows EX load) blocks IF/ID.
    logic stall_ifid;
    // Pipeline squash: control-flow change in EX flushes IF/ID.
    logic squash_ifid;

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
            if_instr <= '0; if_valid <= 1'b0;
        end else if (imem_ready && !stall_ifid) begin
            if_instr <= imem_rdata;
            if_valid <= 1'b1;
        end
    end

    assign imem_addr = pc;

    // ---------------- IF -> ID ----------------
    always_ff @(posedge clk) begin
        if (reset) begin
            id_instr <= '0; id_pc <= '0; id_valid <= 1'b0;
        end else if (!stall_ifid) begin
            id_instr <= squash_ifid ? 32'h00000013 : if_instr;  // nop on squash
            id_pc    <= pc;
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

    assign is_custom0 = (opcode == 7'b0001011);      // 0x0B
    assign is_op_imm  = (opcode == 7'b0010011);      // 0x13
    assign is_load    = (opcode == 7'b0000011);
    assign is_store   = (opcode == 7'b0100011);
    assign is_branch  = (opcode == 7'b1100011);
    assign is_jal     = (opcode == 7'b1101111);
    assign is_jalr    = (opcode == 7'b1100111);
    assign is_auipc   = (opcode == 7'b0010111);
    assign is_lui     = (opcode == 7'b0110111);

    // ---------------- Register read ----------------
    always_comb begin
        rs1_val = (rs1 == 5'd0) ? '0 : regfile[rs1];
        rs2_val = (rs2 == 5'd0) ? '0 : regfile[rs2];
        // Forward MEM-stage writeback value if it targets an ID-source reg.
        if (mem_rd_we && mem_rd_addr != 5'd0) begin
            if (mem_rd_addr == rs1) rs1_val = mem_rd_val;
            if (mem_rd_addr == rs2) rs2_val = mem_rd_val;
        end
        // Forward EX-stage ALU result if it targets an ID-source reg and MEM
        // is not already forwarding to that same reg (MEM is newer, wins on
        // per-register conflict).
        if (ex_valid && ex_rd != 5'd0) begin
            if (!(mem_rd_we && mem_rd_addr != 5'd0 && mem_rd_addr == rs1 && rs1 != 5'd0) &&
                rs1 != 5'd0 && ex_rd == rs1) rs1_val = ex_alu_out;
            if (!(mem_rd_we && mem_rd_addr != 5'd0 && mem_rd_addr == rs2 && rs2 != 5'd0) &&
                rs2 != 5'd0 && ex_rd == rs2) rs2_val = ex_alu_out;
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
            ex_is_branch <= is_branch;
            ex_is_jal    <= is_jal;
            ex_is_jalr   <= is_jalr;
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

    always_comb begin
        ex_alu_out = '0;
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
                if (ex_funct7 == 7'b0100000) ex_alu_out = alu_a >>> alu_b[4:0];                       // SRA/SRAI
                else                         ex_alu_out = alu_a >> alu_b[4:0];                        // SRL/SRLI
            end
            3'b110: ex_alu_out = alu_a | alu_b;                                                       // OR/ORI
            3'b111: ex_alu_out = alu_a & alu_b;                                                       // AND/ANDI
            default: ex_alu_out = alu_sum;
        endcase
        // MUL/DIV (RV32IM)
        if (ex_opcode == 7'b0110011 && ex_funct7 == 7'b0000001) begin
            unique case (ex_funct3)
                3'b000: ex_alu_out = alu_a * alu_b;              // MUL
                3'b001: ex_alu_out = $signed(alu_a) * $signed(alu_b); // MULH
                3'b010: ex_alu_out = $signed(alu_a) * alu_b;     // MULHSU
                3'b011: ex_alu_out = alu_a * alu_b;              // MULHU
                3'b100: ex_alu_out = alu_b != 0 ? $signed(alu_a) / $signed(alu_b) : -1; // DIV
                3'b101: ex_alu_out = alu_b != 0 ? alu_a / alu_b : -1;       // DIVU
                3'b110: ex_alu_out = alu_b != 0 ? $signed(alu_a) % $signed(alu_b) : alu_a; // REM
                3'b111: ex_alu_out = alu_b != 0 ? alu_a % alu_b : alu_a;    // REMU
            endcase
        end
        // LUI / AUIPC
        if (ex_opcode == 7'b0110111) ex_alu_out = alu_b;                                              // LUI
        if (ex_opcode == 7'b0010111) ex_alu_out = alu_a + alu_b;                                      // AUIPC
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

    // Load-use stall: if EX is a load and ID needs its destination register.
    assign stall_ifid = ex_valid && is_load &&
                        (id_valid && ((rs1 == ex_rd && ex_rd != 5'd0) ||
                                      (rs2 == ex_rd && ex_rd != 5'd0)));
    assign squash_ifid = ex_valid && ex_ctrl_flow;

    // ---------------- MEM stage: data memory + RoCC response ----------------
    always_ff @(posedge clk) begin
        if (reset) begin
            mem_rd_val   <= '0; mem_rd_addr <= '0; mem_rd_we <= 1'b0;
        end else begin
            mem_rd_we <= 1'b0;
            // default: ALU result writes back (unless load/store override)
            mem_rd_val <= ex_alu_out;
            mem_rd_addr <= ex_rd;

            if (ex_valid && !is_load && !is_store)
                mem_rd_we <= 1'b1;
            if (ex_valid && (is_load || is_store)) begin
                mem_rd_we <= (ex_opcode == 7'b0100011);
                mem_rd_val <= alu_sum;  // address
                mem_rd_addr <= ex_rd;
            end

            // load response: sign/zero-extend byte/half/word
            if (dmem_resp_valid) begin
                mem_rd_we <= 1'b1;
                mem_rd_addr <= ex_rd;
                unique case (ex_funct3)
                    3'b000: mem_rd_val <= {{24{dmem_resp_rdata[7]}}, dmem_resp_rdata[7:0]};   // LB
                    3'b001: mem_rd_val <= {{16{dmem_resp_rdata[15]}}, dmem_resp_rdata[15:0]}; // LH
                    3'b010: mem_rd_val <= dmem_resp_rdata;                                    // LW
                    3'b100: mem_rd_val <= {24'b0, dmem_resp_rdata[7:0]};                      // LBU
                    3'b101: mem_rd_val <= {16'b0, dmem_resp_rdata[15:0]};                     // LHU
                    default:  mem_rd_val <= dmem_resp_rdata;
                endcase
            end

            // RoCC response capture
            if (rocc_resp_valid) begin
                mem_rd_val <= rocc_resp_data;
                mem_rd_addr <= rocc_resp_rd;
                mem_rd_we <= 1'b1;
            end
        end
    end

    // ---------------- Writeback ----------------
    always_ff @(posedge clk) begin
        if (reset) begin
            for (int i = 0; i < 32; i++) regfile[i] <= '0;
        end else begin
            if (mem_rd_we && mem_rd_addr != 5'd0)
                regfile[mem_rd_addr] <= mem_rd_val;
        end
    end

    // ---------------- RoCC command issue (custom-0) ----------------
    logic cmd_pending;
    always_ff @(posedge clk) begin
        if (reset) begin
            rocc_cmd_valid <= 1'b0; cmd_pending <= 1'b0;
        end else begin
            if (ex_valid && is_custom0 && !cmd_pending && rocc_cmd_ready) begin
                rocc_cmd_valid <= 1'b1;
                cmd_pending <= 1'b1;
            end else if (rocc_cmd_valid && rocc_cmd_ready) begin
                rocc_cmd_valid <= 1'b0;
                cmd_pending <= 1'b0;
            end
        end
    end

    assign rocc_cmd_funct7 = ex_funct7;
    assign rocc_cmd_funct3 = ex_funct3;
    assign rocc_cmd_rs1    = ex_rs1_val;
    assign rocc_cmd_rs2    = ex_rs2_val;
    assign rocc_cmd_rd     = ex_rd;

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
    assign top_mem_rd_we    = mem_rd_we;
    assign top_mem_rd_addr  = mem_rd_addr;
    assign top_mem_rd_val   = mem_rd_val;
    assign top_ex_opcode    = ex_opcode;
    assign top_id_instr     = id_instr;
    assign top_ex_instr     = {ex_opcode, ex_funct7, ex_rs2, ex_rs1, ex_funct3, ex_rd};

    // RoCC response ready: accept whenever
    assign rocc_resp_ready = 1'b1;

    // ---------------- Data memory ----------------
    logic ex_is_load, ex_is_store;
    assign ex_is_load  = (ex_opcode == 7'b0000011);
    assign ex_is_store = (ex_opcode == 7'b0100011);
    assign dmem_req_valid  = ex_valid && (ex_is_load || ex_is_store) && !cmd_pending;
    assign dmem_req_addr   = alu_sum;
    assign dmem_req_wen    = ex_valid && ex_is_store;
    assign dmem_req_wdata  = ex_rs2_val;
    assign dmem_req_size   = ex_funct3[1:0];

    // ---------------- Cycle / instr counters ----------------
    always_ff @(posedge clk) begin
        if (reset) begin
            mcycle <= '0; minstret <= '0;
        end else begin
            mcycle <= mcycle + 1'b1;
            if (ex_valid && !cmd_pending)
                minstret <= minstret + 1'b1;
        end
    end

    // Tie off unused input so no UNUSEDSIGNAL warning.
    logic _unused;
    assign _unused = dmem_req_ready;

endmodule
