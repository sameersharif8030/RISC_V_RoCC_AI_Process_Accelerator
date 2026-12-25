// mac_pe.sv — Single INT8 MAC processing element.
// Output-stationary PE: acc = acc + (int8)a * (int8)b, accumulate into int32.
// Synchronous active-high reset. Single clock, no CDC.
//
// Overflow: the true sum acc + product is computed in (ACC_W+1) bits. If it
// falls outside the int32 range, ovf is asserted for that cycle and acc is
// clamped to the nearest int32 bound (no silent wrap). The top level ORs ovf
// across the array into the sticky error flag.
module mac_pe #(
    parameter DATA_W = 8,
    parameter ACC_W  = 32
) (
    input  logic                  clk,
    input  logic                  reset,   // active high
    input  logic                  en,      // accumulate this cycle
    input  logic                  clear_acc, // synchronous: acc <= 0 next cycle
    input  logic signed [DATA_W-1:0] a,
    input  logic signed [DATA_W-1:0] b,
    output logic signed [ACC_W-1:0]  acc,
    output logic                  ovf      // pulse: this cycle's add overflowed int32
);

    logic signed [ACC_W-1:0] product;
    logic signed [ACC_W:0]   sum_wide;   // one extra bit for overflow detection
    logic signed [ACC_W-1:0] acc_next;

    // Sign-extend operands to ACC_W before multiplying so the product is
    // computed at full int32 width (8x8->16 would truncate 127*127=16129).
    logic signed [ACC_W-1:0] a_ext;
    logic signed [ACC_W-1:0] b_ext;
    assign a_ext = {{(ACC_W-DATA_W){a[DATA_W-1]}}, a};
    assign b_ext = {{(ACC_W-DATA_W){b[DATA_W-1]}}, b};

    // int8 x int8 -> int32 product (sign-extended multiply)
    assign product = a_ext * b_ext;

    // Widen acc and product to ACC_W+1 bits BEFORE adding, so the 33-bit
    // sum correctly detects overflow that a 32-bit add would hide.
    logic signed [ACC_W:0] acc_ext;
    logic signed [ACC_W:0] product_ext;
    assign acc_ext = {acc[ACC_W-1], acc};
    assign product_ext = {product[ACC_W-1], product};

    // INT32 bounds in (ACC_W+1)-bit two's complement (width-annotated hex
    // literals avoid Verilator truncating the sign bit of -2^31):
    //   INT32_MIN = -2^31  = 33'h1_8000_0000
    //   INT32_MAX =  2^31-1 = 33'h0_7fff_ffff
    localparam logic signed [ACC_W:0] INT32_MIN_33 = 33'sh1_8000_0000;
    localparam logic signed [ACC_W:0] INT32_MAX_33 = 33'sh0_7fff_ffff;
    // 32-bit clamp values for assignment to acc.
    localparam logic signed [ACC_W-1:0] INT32_MIN = 32'sh8000_0000;
    localparam logic signed [ACC_W-1:0] INT32_MAX = 32'sh7fff_ffff;

    always_comb begin
        sum_wide = acc_ext + product_ext;   // 33-bit add, no premature overflow
        if (clear_acc) begin
            acc_next = '0;
            ovf = 1'b0;
        end else if (en) begin
            if (sum_wide < INT32_MIN_33) begin   // sum < INT32_MIN
                acc_next = INT32_MIN;
                ovf = 1'b1;
            end else if (sum_wide > INT32_MAX_33) begin  // sum > INT32_MAX
                acc_next = INT32_MAX;
                ovf = 1'b1;
            end else begin
                acc_next = sum_wide[ACC_W-1:0];
                ovf = 1'b0;
            end
        end else begin
            acc_next = acc;
            ovf = 1'b0;
        end
    end

    always_ff @(posedge clk) begin
        if (reset)
            acc <= '0;
        else
            acc <= acc_next;
    end

    // Combinational hygiene: ovf only when en.
    always_comb begin
        if (ovf && !en)
            $error("mac_pe: ovf asserted without en");
    end

endmodule
