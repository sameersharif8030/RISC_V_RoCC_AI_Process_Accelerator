// scratchpad.sv — Parameterized dual-bank scratchpad, synchronous read, write-through.
// Depth SPAD_DEPTH words of 32 bits. Every address/length field is
//   SPAD_ADDR_W = $clog2(SPAD_DEPTH)
// bits, derived from the parameter. An elaboration-time guard ($error) fires if
// SPAD_ADDR_W exceeds the instruction field width used to carry a scratchpad
// address/length (16 bits), so there is never silent overflow.
//
// Dual bank: two independent single-ported banks interleaved by address[0].
//   - Reads are synchronous (registered): rdata available next cycle after addr.
//   - Writes are write-through to the addressed bank.
//   - Bank select = addr[0]; each bank holds SPAD_DEPTH/2 words.
//
// Behind a wrapper this can be swapped for a vendor SRAM macro; the wrapper
// presents the same spad_addr/spad_wdata/spad_we/spad_rdata interface. The
// behavioral model below is a register array.
//
// Synchronous active-high reset. Single clock, no CDC.
module scratchpad #(
    parameter int SPAD_DEPTH = 1024,
    parameter int DATA_W     = 32
) (
    input  logic                           clk,
    input  logic                           reset,   // active high
    input  logic                           we,      // write enable
    input  logic [$clog2(SPAD_DEPTH)-1:0]  addr,    // word address
    input  logic signed [DATA_W-1:0]       wdata,   // write data
    output logic signed [DATA_W-1:0]       rdata    // read data (synchronous/registered)
);

    localparam int SPAD_ADDR_W = $clog2(SPAD_DEPTH);
    localparam int BANK_DEPTH  = SPAD_DEPTH / 2;

    // Elaboration-time guard: address/length fields are 16 bits in the ISA
    // packing (rs2[15:0] = spad addr, rs2[31:16] = len). If the derived width
    // exceeds 16, we cannot encode all addresses -> hard error at elaboration.
    initial begin
        if (SPAD_ADDR_W > 16)
            $error("scratchpad: SPAD_ADDR_W exceeds ISA address/length field width");
        if (SPAD_DEPTH < 2 || (SPAD_DEPTH & (SPAD_DEPTH-1)) != 0)
            $error("scratchpad: SPAD_DEPTH must be a power of two >= 2");
    end

    logic signed [DATA_W-1:0] bank0 [BANK_DEPTH-1:0];
    logic signed [DATA_W-1:0] bank1 [BANK_DEPTH-1:0];

    logic                     bank_sel;
    logic [$clog2(BANK_DEPTH)-1:0] bank_addr;

    assign bank_sel  = addr[0];
    assign bank_addr = addr[SPAD_ADDR_W-1:1];

    // Write path: write-through to selected bank. Reset clears the array so
    // reset leaves no stale state (spec section 15).
    always_ff @(posedge clk) begin
        if (reset) begin
            for (int i = 0; i < BANK_DEPTH; i++) begin
                bank0[i] <= '0;
                bank1[i] <= '0;
            end
        end else if (we) begin
            if (!bank_sel)
                bank0[bank_addr] <= wdata;
            else
                bank1[bank_addr] <= wdata;
        end
    end

    // Read path: synchronous (registered) read from selected bank
    logic signed [DATA_W-1:0] rdata_raw;
    always_comb begin
        if (!bank_sel)
            rdata_raw = bank0[bank_addr];
        else
            rdata_raw = bank1[bank_addr];
    end

    always_ff @(posedge clk) begin
        if (reset)
            rdata <= '0;
        else
            rdata <= rdata_raw;
    end

    // No X on rdata after reset.
    assert property (@(posedge clk) disable iff (reset)
        ! $isunknown(rdata)) else
        $error("scratchpad: X detected on rdata");

endmodule
