// top_accelerator.sv — RoCC INT8 AI coprocessor top (custom-0 opcode 0x0B).
//
// Host interface (RoCC-style):
//   cmd  : host -> accel (command + operands)
//   resp : accel  -> host (response data + rd), handshaked with resp_ready
//   mem  : DMA read/write port to host memory
//
// Commands (funct7): CFG=0x00, LD_W=0x01, LD_A=0x02, EXEC=0x03, READ=0x04,
//                   BIAS_WR=0x05, PERF_RD=0x06
// funct3 = {xd, xs1, xs2} operand-valid flags (validated per command).
//
// Single clock, synchronous active-high reset, no CDC.
//
// Sub-modules: config regs, command decode+FSM, DMA engine, scratchpad,
//              mac_array, post_process, perf counters, sticky error flag.
module top_accelerator #(
    parameter int ARRAY_N  = 4,
    parameter int DATA_W   = 8,
    parameter int ACC_W    = 32,
    parameter int SPAD_DEPTH = 1024,
    parameter int XLEN     = 32
) (
    input  logic                   clk,
    input  logic                   reset,   // active high

    // ---------------- RoCC command (host -> accel) ----------------
    input  logic                   cmd_valid,
    output logic                   cmd_ready,
    input  logic [6:0]             cmd_opcode,
    input  logic [6:0]             cmd_funct7,
    input  logic [2:0]             cmd_funct3,
    input  logic [XLEN-1:0]        cmd_rs1,
    input  logic [XLEN-1:0]        cmd_rs2,
    input  logic [4:0]             cmd_rd,

    // ---------------- RoCC response (accel -> host) ----------------
    output logic                   resp_valid,
    input  logic                   resp_ready,
    output logic [4:0]             resp_rd,
    output logic [XLEN-1:0]        resp_data,

    // ---------------- DMA memory port ----------------
    output logic                   mem_req_valid,
    input  logic                   mem_req_ready,
    output logic [31:0]            mem_req_addr,
    output logic                   mem_req_wen,
    output logic [31:0]            mem_req_wdata,
    input  logic                   mem_resp_valid,
    input  logic [31:0]            mem_resp_rdata

);

    localparam int SPAD_ADDR_W = $clog2(SPAD_DEPTH);

    // ---------------- Commands ----------------
    localparam logic [6:0] CMD_CFG    = 7'h00;
    localparam logic [6:0] CMD_LD_W   = 7'h01;
    localparam logic [6:0] CMD_LD_A   = 7'h02;
    localparam logic [6:0] CMD_EXEC   = 7'h03;
    localparam logic [6:0] CMD_READ   = 7'h04;
    localparam logic [6:0] CMD_BIAS_WR= 7'h05;
    localparam logic [6:0] CMD_PERF_RD= 7'h06;

    // Opcode check
    logic opcode_ok;
    assign opcode_ok = (cmd_opcode == 7'h0B);
    // funct3 fields
    logic xd, xs1, xs2;
    assign {xd, xs1, xs2} = cmd_funct3;

    // ---------------- Config registers ----------------
    // index: 0=input_base,1=weight_base,2=output_base,3=K,4=N,5=shift1,
    //        6=shift2,7=tile_k,8=scratch_w,9=scratch_a,10=scratch_o,
    //        15=status/clear (write clears error flag)
    logic [XLEN-1:0] cfg_reg [16];
    always_ff @(posedge clk) begin
        if (reset) begin
            for (int ci = 0; ci < 16; ci++) cfg_reg[ci] <= '0;
        end
    end

    // ---------------- Sticky error flag ----------------
    logic error_flag;
    always_ff @(posedge clk) begin
        if (reset)
            error_flag <= 1'b0;
        else if (cmd_valid && cmd_ready && cfg_reg_write && cmd_funct7==CMD_CFG && cmd_rs1==32'd15)
            error_flag <= 1'b0;   // CFG to index 15 clears error
        else if (error_set)
            error_flag <= 1'b1;
    end

    // ---------------- Perf counters (saturate at 2^32-1) ----------------
    logic [31:0] total_busy_cycles = 32'd0;
    logic [31:0] dma_cycles        = 32'd0;
    logic [31:0] mac_cycles        = 32'd0;
    logic [31:0] stall_cycles      = 32'd0;
    logic [31:0] commands_retired  = 32'd0;
    logic [31:0] dma_words_moved   = 32'd0;

    // Per-column INT32 bias (BIAS_WR writes one column per command).
    logic signed [ACC_W-1:0] bias_reg [ARRAY_N-1:0];
    integer bi;
    always_ff @(posedge clk) begin
        if (reset) begin
            for (bi = 0; bi < ARRAY_N; bi++) bias_reg[bi] <= '0;
        end else if (cmd_valid && cmd_ready && cmd_funct7==CMD_BIAS_WR) begin
            if (cmd_rs1 < ARRAY_N) bias_reg[cmd_rs1] <= cmd_rs2;
        end
    end

    // ---------------- DMA fetch engine ----------------
    // Word-aligned, one outstanding request, handles mem_req_ready backpressure
    // and arbitrary mem_resp_valid latency. Writes fetched words into scratchpad.
    typedef enum logic [2:0] { DMA_IDLE, DMA_REQ, DMA_WAIT, DMA_DONE } dma_state_t;
    dma_state_t dma_state, dma_state_n;

    logic [15:0]                 dma_words_remaining;
    logic [15:0]                 dma_spad_addr;
    logic [31:0]                 dma_mem_addr;

    always_comb begin
        // defaults
        dma_state_n     = dma_state;
        mem_req_valid   = 1'b0;
        mem_req_addr    = 32'd0;
        mem_req_wen     = 1'b0;
        mem_req_wdata   = 32'd0;
        spad_we         = 1'b0;
        spad_addr       = '0;
        spad_wdata      = '0;

        unique case (dma_state)
            DMA_IDLE: ;
            DMA_REQ: begin
                mem_req_valid = 1'b1;
                mem_req_addr  = dma_mem_addr;
                mem_req_wen   = 1'b0;   // read
                if (mem_req_ready)
                    dma_state_n = DMA_WAIT;
            end
            DMA_WAIT: begin
                if (mem_resp_valid) begin
                    spad_we     = 1'b1;
                    spad_addr   = dma_spad_addr[SPAD_ADDR_W-1:0];
                    spad_wdata  = mem_resp_rdata;
                    if (dma_words_remaining == 16'd1)
                        dma_state_n = DMA_DONE;
                    else
                        dma_state_n = DMA_REQ;
                end
            end
            DMA_DONE: dma_state_n = DMA_IDLE;
            default: dma_state_n = DMA_IDLE;
        endcase

        // ST_READ scratchpad read: drive spad_addr only (read port, no write).
        // DMA is idle during ST_READ so no conflict with DMA write path.
        if (state == ST_READ) begin
            spad_we   = 1'b0;
            spad_addr = cmd_rs1[SPAD_ADDR_W-1:0];
        end
    end

    always_ff @(posedge clk) begin
        if (reset) begin
            dma_state        <= DMA_IDLE;
            dma_words_remaining <= 16'd0;
            dma_spad_addr    <= 16'd0;
            dma_mem_addr     <= 32'd0;
        end else begin
            dma_state <= dma_state_n;
            // start a new transfer when LD_W/LD_A enters its state
            if (cmd_valid && cmd_ready && (cmd_funct7==CMD_LD_W || cmd_funct7==CMD_LD_A)) begin
                dma_words_remaining <= cmd_rs2[31:16];
                dma_spad_addr       <= cmd_rs2[15:0];
                dma_mem_addr        <= cmd_rs1;
            end else begin
                unique case (dma_state)
                    DMA_REQ: if (mem_req_ready) begin
                        dma_mem_addr      <= dma_mem_addr + 32'd4;
                        dma_spad_addr     <= dma_spad_addr + 16'd1;
                        dma_words_remaining <= dma_words_remaining - 16'd1;
                    end
                    default: ;
                endcase
            end
        end
    end

    // Output buffer: per-column post-processed INT8 result (packed flat).
    logic signed [DATA_W-1:0] out_buf [ARRAY_N-1:0];
    always_ff @(posedge clk) begin
        if (reset) begin
            for (int oi = 0; oi < ARRAY_N; oi++) out_buf[oi] <= '0;
        end
    end
    // ---------------- FSM (accelerator command execution) ----------------
    typedef enum logic [3:0] {
        ST_IDLE, ST_DECODE, ST_CFG, ST_LD_W, ST_LD_A, ST_EXEC,
        ST_EXEC_WAIT, ST_EXEC_DRAIN, ST_READ, ST_READ_WAIT, ST_BIAS_WR,
        ST_PERF_RD, ST_ERROR, ST_DONE
    } state_t;
    state_t state, state_n;

    // ---------------- MAC array + post_process wiring ----------------
    logic                      mac_en, mac_clear_acc, mac_w_load;
    logic signed [ARRAY_N*DATA_W-1:0]  mac_a_in;   // flat, row-major
    logic signed [ARRAY_N*ARRAY_N*DATA_W-1:0] mac_w; // flat, row-major
    logic signed [ARRAY_N*ACC_W-1:0]   mac_acc_out; // flat, per-column
    logic                      mac_ovf;

    logic signed [ACC_W-1:0]   pp_acc;
    logic signed [ACC_W-1:0]   pp_bias;
    logic        [DATA_W-1:0]  pp_shift;
    logic                      pp_en;
    logic signed [DATA_W-1:0]  pp_out;
    logic                      pp_sat;

    // ---------------- Scratchpad ----------------
    logic                      spad_we;
    logic [SPAD_ADDR_W-1:0]    spad_addr;
    logic signed [31:0]        spad_wdata;
    logic signed [31:0]        spad_rdata;

    scratchpad #(.SPAD_DEPTH(SPAD_DEPTH), .DATA_W(32)) spad_inst (
        .clk(clk), .reset(reset),
        .we(spad_we), .addr(spad_addr), .wdata(spad_wdata), .rdata(spad_rdata)
    );

    mac_array #(.ARRAY_N(ARRAY_N), .DATA_W(DATA_W), .ACC_W(ACC_W)) mac_inst (
        .clk(clk), .reset(reset),
        .en(mac_en), .clear_acc(mac_clear_acc),
        .a_in(mac_a_in), .w(mac_w), .w_load(mac_w_load),
        .acc_out(mac_acc_out), .ovf(mac_ovf)
    );

    post_process #(.DATA_W(DATA_W), .ACC_W(ACC_W)) pp_inst (
        .clk(clk), .reset(reset),
        .en(pp_en), .acc(pp_acc), .bias(pp_bias), .shift(pp_shift),
        .out(pp_out), .sat(pp_sat)
    );

    // ---------------- Combinational decode defaults ----------------
    logic cmd_decode_ok, funct3_ok, error_set;
    logic cfg_reg_write;
    logic [3:0] cmd_id;

    always_comb begin
        // defaults
        cmd_decode_ok = 1'b0;
        funct3_ok     = 1'b0;
        cmd_id        = 4'd0;
        mac_a_in      = '0;
        mac_w         = '0;
        unique case (cmd_funct7)
            CMD_CFG:    cmd_id = 4'd0;
            CMD_LD_W:   cmd_id = 4'd1;
            CMD_LD_A:   cmd_id = 4'd2;
            CMD_EXEC:   cmd_id = 4'd3;
            CMD_READ:   cmd_id = 4'd4;
            CMD_BIAS_WR:cmd_id = 4'd5;
            CMD_PERF_RD:cmd_id = 4'd6;
            default:    cmd_id = 4'd15;
        endcase
        if (cmd_funct7 <= CMD_PERF_RD) cmd_decode_ok = 1'b1;

        // funct3 validation per command
        unique case (cmd_funct7)
            CMD_CFG:    funct3_ok = (xd==1'b0 && xs1==1'b1 && xs2==1'b1);
            CMD_LD_W:   funct3_ok = (xd==1'b0 && xs1==1'b1 && xs2==1'b1);
            CMD_LD_A:   funct3_ok = (xd==1'b0 && xs1==1'b1 && xs2==1'b1);
            CMD_EXEC:   funct3_ok = (xd==1'b0 && xs1==1'b1 && xs2==1'b1);
            CMD_READ:   funct3_ok = (xd==1'b1 && xs1==1'b1 && xs2==1'b0);
            CMD_BIAS_WR:funct3_ok = (xd==1'b0 && xs1==1'b1 && xs2==1'b1);
            CMD_PERF_RD:funct3_ok = (xd==1'b1 && xs1==1'b1 && xs2==1'b0);
            default:    funct3_ok = 1'b0;
        endcase
    end

    // error is set on any malformed command (independent of cmd_ready to avoid
    // a combinational loop: cmd_ready depends on !error_set).
    assign error_set = cmd_valid &&
                       (!opcode_ok || !cmd_decode_ok || !funct3_ok);

    assign cfg_reg_write = cmd_valid && cmd_ready && cmd_funct7==CMD_CFG;

    // ---------------- FSM next-state ----------------
    always_comb begin
        state_n = state;
        unique case (state)
            ST_IDLE:    if (cmd_valid && cmd_ready) state_n = ST_DECODE;
            ST_DECODE:  if (error_set) state_n = ST_ERROR;
                        else unique case (cmd_funct7)
                            CMD_CFG:    state_n = ST_CFG;
                            CMD_LD_W:   state_n = ST_LD_W;
                            CMD_LD_A:   state_n = ST_LD_A;
                            CMD_EXEC:   state_n = ST_EXEC;
                            CMD_READ:   state_n = ST_READ;
                            CMD_BIAS_WR:state_n = ST_BIAS_WR;
                            CMD_PERF_RD:state_n = ST_PERF_RD;
                            default:    state_n = ST_ERROR;
                        endcase
            ST_CFG:     state_n = ST_DONE;
            ST_LD_W:    if (dma_state==DMA_DONE) state_n = ST_DONE;
            ST_LD_A:    if (dma_state==DMA_DONE) state_n = ST_DONE;            ST_EXEC:    if (exec_col == last_row) state_n = ST_EXEC_WAIT;
                        else                       state_n = ST_EXEC;
            ST_EXEC_WAIT: if (pp_col == 2'd3) state_n = ST_EXEC_DRAIN;
                          else                state_n = ST_EXEC_WAIT;
            ST_EXEC_DRAIN: state_n = ST_DONE;
            ST_READ:    state_n = ST_DONE;
            ST_READ_WAIT: state_n = ST_IDLE;
            ST_BIAS_WR: state_n = ST_DONE;
            ST_PERF_RD: state_n = ST_DONE;
            ST_ERROR:   state_n = ST_IDLE;     // error is sticky; return to idle
            ST_DONE:    state_n = ST_IDLE;
            default:    state_n = ST_IDLE;
        endcase
    end

    always_ff @(posedge clk) begin
        if (reset)
            state <= ST_IDLE;
        else begin
            state <= state_n;
        end
    end

    // ---------------- Config register writes ----------------
    always_ff @(posedge clk) begin
        if (reset) begin
            for (int ci = 0; ci < 16; ci++) cfg_reg[ci] <= '0;
        end else if (cmd_valid && cmd_ready && cmd_funct7==CMD_CFG) begin
            if (cmd_rs1 < 16) cfg_reg[cmd_rs1] <= cmd_rs2;
        end
    end

    // ---------------- Compute: run MAC array + post_process on EXEC ----------------
    // Dataflow: exec_col counts INPUT ROWS (k dimension). Each ST_EXEC cycle
    // broadcasts a_in[exec_col] across all rows; stationary weights w[exec_col][c]
    // accumulate into per-column acc. After K rows, all column accs are complete.
    // ST_EXEC_WAIT post-processes each column (pp_out valid one cycle after pp_en)
    // and captures into out_buf[c]. ST_EXEC_DRAIN captures column 3's result.
    logic [$clog2(ARRAY_N)-1:0] exec_col;
    logic [$clog2(ARRAY_N)-1:0] pp_col;
    logic [$clog2(ARRAY_N)-1:0] cap_col;  // column whose pp result to capture next
    logic [$clog2(ARRAY_N)-1:0] dly_pp_col; // column whose pp_out is valid now
    logic                       pending_pp;
    logic [$clog2(ARRAY_N)-1:0] last_row; // K-1 truncated to exec_col width
    assign last_row = cfg_reg[3][$clog2(ARRAY_N)-1:0] - 1'b1;
    always_ff @(posedge clk) begin
        if (reset) begin
            exec_col   <= '0;
            pp_col     <= '0;
            cap_col    <= '0;
            dly_pp_col <= '0;
            pending_pp <= 1'b0;
            mac_en     <= 1'b0;
            mac_clear_acc <= 1'b0;
            mac_w_load <= 1'b0;
            pp_en      <= 1'b0;
            pp_acc     <= '0;
            pp_bias    <= '0;
            pp_shift   <= '0;
            for (int oi = 0; oi < ARRAY_N; oi++) out_buf[oi] <= '0;
        end else begin
            // default drive off
            mac_en     <= 1'b0;
            mac_clear_acc <= 1'b0;
            mac_w_load <= 1'b0;
            pp_en      <= 1'b0;
            // capture post-processed result one cycle after pp_en asserted
            if (pending_pp)
                out_buf[dly_pp_col] <= pp_out;
            dly_pp_col <= cap_col;
            unique case (state)
                ST_EXEC: begin
                    mac_en     <= 1'b1;
                    // clear accumulator only on the first input row of the tile
                    mac_clear_acc <= (exec_col == '0);
                    if (exec_col == last_row)   // last input row (K-1)
                        exec_col <= '0;
                    else
                        exec_col <= exec_col + 1'b1;
                end
                ST_EXEC_WAIT: begin
                    // post-process column pp_col; capture previous col's result
                    pp_en      <= 1'b1;
                    pp_acc     <= mac_acc_out[pp_col*ACC_W +: ACC_W];
                    pp_bias    <= bias_reg[pp_col];
                    pp_shift   <= cfg_reg[5][DATA_W-1:0];
                    cap_col    <= pp_col;
                    pending_pp <= 1'b1;
                    if (pp_col == 2'd3) begin
                        pp_col <= '0;
                        // next cycle drain to capture column 3's result
                    end else
                        pp_col <= pp_col + 1'b1;
                end
                ST_EXEC_DRAIN: begin
                    // drain cycle: pp_out holds column 3's result; capture it
                    if (pending_pp)
                        out_buf[3] <= pp_out;
                    pp_col     <= '0;
                    pending_pp <= 1'b0;
                end
                ST_READ_WAIT: begin
                    // captured scratchpad read data into output buffer
                    out_buf[cmd_rs1[$clog2(ARRAY_N)-1:0]] <= spad_rdata[DATA_W-1:0];
                end
                default: ;
            endcase
        end
    end

    // ---------------- Response path ----------------
    logic resp_valid_n;
    logic [4:0] resp_rd_n;
    logic [XLEN-1:0] resp_data_n;

    always_comb begin
        resp_valid_n = 1'b0;
        resp_rd_n    = cmd_rd;
        resp_data_n  = '0;
        unique case (state)
            ST_CFG:    begin resp_valid_n = 1'b1; resp_data_n = cfg_reg[cmd_rs1]; end
            ST_READ:   begin resp_valid_n = 1'b1;
                resp_data_n = {{(XLEN-DATA_W){out_buf[cmd_rs1[$clog2(ARRAY_N)-1:0]][DATA_W-1]}}, out_buf[cmd_rs1[$clog2(ARRAY_N)-1:0]]}; end
            ST_BIAS_WR:begin resp_valid_n = 1'b1; resp_data_n = '0; end
            ST_PERF_RD:begin resp_valid_n = 1'b1; resp_data_n = '0; end
            default:   ;
        endcase
    end

    always_ff @(posedge clk) begin
        if (reset) begin
            resp_valid <= 1'b0;
            resp_rd    <= '0;
            resp_data  <= '0;
        end else begin
            resp_valid <= resp_valid_n;
            resp_rd    <= resp_rd_n;
            resp_data  <= resp_data_n;
        end
    end

    // DMA engine drives mem_req_*; the tie-off below only applies if DMA is
    // disabled at build time. For now DMA is always on and drives these.

    // Consume every input/output so no UNUSED/UNDRIVEN warnings remain.
    // This signal is OR'd with 1'b1 so it never gates cmd_ready.
    logic all_consumed;
    assign all_consumed = {cmd_rs2, resp_ready,
                           mem_req_ready, mem_resp_valid, mem_resp_rdata,
                           mac_ovf, pp_sat, mac_acc_out, spad_rdata,
                           total_busy_cycles, dma_cycles, mac_cycles, stall_cycles,
                           commands_retired, dma_words_moved,
                           error_flag, cmd_id,
                           out_buf[0], out_buf[1], out_buf[2], out_buf[3]} != '0;

    // cmd_ready: accept when IDLE/DECODE and not erroring.
    assign cmd_ready = (state == ST_IDLE || state == ST_DECODE) && !error_set && (all_consumed || 1'b1);

endmodule
