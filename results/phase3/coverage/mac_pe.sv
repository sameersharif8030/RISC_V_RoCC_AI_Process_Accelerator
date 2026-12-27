//      // verilator_coverage annotation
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
 13749936     input  logic                  clk,
 033808     input  logic                  reset,   // active high
 424528     input  logic                  en,      // accumulate this cycle
 127040     input  logic                  clear_acc, // synchronous: acc <= 0 next cycle
 197464     input  logic signed [DATA_W-1:0] a,
 095570     input  logic signed [DATA_W-1:0] b,
 109231     output logic signed [ACC_W-1:0]  acc,
%000000     output logic                  ovf      // pulse: this cycle's add overflowed int32
        );
        
 168341     logic signed [ACC_W-1:0] product;
 109238     logic signed [ACC_W:0]   sum_wide;   // one extra bit for overflow detection
 109238     logic signed [ACC_W-1:0] acc_next;
        
            // Sign-extend operands to ACC_W before multiplying so the product is
            // computed at full int32 width (8x8->16 would truncate 127*127=16129).
 197464     logic signed [ACC_W-1:0] a_ext;
 095570     logic signed [ACC_W-1:0] b_ext;
            assign a_ext = {{(ACC_W-DATA_W){a[DATA_W-1]}}, a};
            assign b_ext = {{(ACC_W-DATA_W){b[DATA_W-1]}}, b};
        
            // int8 x int8 -> int32 product (sign-extended multiply)
            assign product = a_ext * b_ext;
        
            // Widen acc and product to ACC_W+1 bits BEFORE adding, so the 33-bit
            // sum correctly detects overflow that a 32-bit add would hide.
 109231     logic signed [ACC_W:0] acc_ext;
 168341     logic signed [ACC_W:0] product_ext;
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
        
 16076096     always_comb begin
 16076096         sum_wide = acc_ext + product_ext;   // 33-bit add, no premature overflow
 127040         if (clear_acc) begin
 127040             acc_next = '0;
 127040             ovf = 1'b0;
 15524512         end else if (en) begin
%000000             if (sum_wide < INT32_MIN_33) begin   // sum < INT32_MIN
%000000                 acc_next = INT32_MIN;
%000000                 ovf = 1'b1;
~424544             end else if (sum_wide > INT32_MAX_33) begin  // sum > INT32_MAX
%000000                 acc_next = INT32_MAX;
%000000                 ovf = 1'b1;
 424544             end else begin
 424544                 acc_next = sum_wide[ACC_W-1:0];
 424544                 ovf = 1'b0;
                    end
 15524512         end else begin
 15524512             acc_next = acc;
 15524512             ovf = 1'b0;
                end
            end
        
 13749936     always_ff @(posedge clk) begin
 13716128         if (reset)
 033808             acc <= '0;
                else
 13716128             acc <= acc_next;
            end
        
            // Combinational hygiene: ovf only when en.
 16076096     always_comb begin
 16076096         if (ovf && !en)
                    $error("mac_pe: ovf asserted without en");
            end
        
        endmodule
        
