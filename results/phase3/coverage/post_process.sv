//      // verilator_coverage annotation
        // post_process.sv — Fused per-output-element post-processing for INT8 inference.
        // Pipeline (combinational, single cycle):
        //   1. Bias add:     v = acc + bias[col]         (INT32 + INT32, 33-bit-safe intermediate)
        //   2. Arithmetic shift: v = v >> shift          (floor toward -inf, standard two's-complement >>)
        //   3. ReLU:         v = max(v, 0)
        //   4. INT8 saturate: v = clamp(v, -128, 127)
        // Output is INT8.
        // Bias is applied exactly once before the final tile (handled by the top-level
        // FSM's clear_acc/preserve semantics); this module only performs the arithmetic.
        // Synchronous active-high reset (outputs cleared). Single clock, no CDC.
        module post_process #(
            parameter DATA_W = 8,
            parameter ACC_W  = 32
        ) (
 859371     input  logic                  clk,
 002113     input  logic                  reset,   // active high
 007939     input  logic                  en,      // register output this cycle
 008867     input  logic signed [ACC_W-1:0] acc,   // accumulated INT32 value
 008870     input  logic signed [ACC_W-1:0] bias,  // per-column INT32 bias
 000974     input  logic        [DATA_W-1:0] shift, // arithmetic right-shift amount
~006829     output logic signed [DATA_W-1:0] out,   // INT8 result
 005429     output logic                  sat      // pulse: INT8 saturation occurred this cycle
        );
        
            // INT32 bounds (33-bit for the intermediate add)
            localparam logic signed [ACC_W:0] INT32_MIN_33 = 33'sh1_8000_0000;  // -2^31
            localparam logic signed [ACC_W:0] INT32_MAX_33 = 33'sh0_7fff_ffff;  //  2^31-1
        
 008886     logic signed [ACC_W:0] add_wide;   // 33-bit bias-add intermediate
 008886     logic signed [ACC_W-1:0] add32;    // clamped to int32
 008862     logic signed [ACC_W-1:0] shifted;  // after arithmetic shift
~005538     logic signed [ACC_W-1:0] relu;     // after ReLU
~007746     logic        [DATA_W-1:0] clamped; // INT8 result in [0,127]
 006176     logic sat_int;
        
            // 1. Bias add in 33-bit intermediate (no silent overflow)
            assign add_wide = $signed({acc[ACC_W-1], acc}) + $signed({bias[ACC_W-1], bias});
        
 1004756     always_comb begin
                // Clamp add to int32 range
 000001         if (add_wide < INT32_MIN_33)
 000001             add32 = 32'sh8000_0000;
 1004754         else if (add_wide > INT32_MAX_33)
 000001             add32 = 32'sh7fff_ffff;
                else
 1004754             add32 = add_wide[ACC_W-1:0];
        
                // 2. Arithmetic right shift (floor toward -inf): >>> on signed value
 1004756         shifted = add32 >>> shift;
        
                // 3. ReLU
 1004756         relu = (shifted < 0) ? 32'sh0000_0000 : shifted;
        
                // 4. INT8 saturation (relu is >= 0 after ReLU, so only upper clamp needed)
                // 32'sd127 is a signed literal; keep both operands signed so negatives
                // are not promoted to unsigned (which wrongly saturates them).
 995574         if (relu > 32'sd127) begin
 009182             clamped = 8'sh7f;         // +127
 009182             sat_int = 1'b1;
 995574         end else begin
 995574             clamped = relu[DATA_W-1:0]; // relu in [0,127] here
 995574             sat_int = 1'b0;
                end
            end
        
 859371     always_ff @(posedge clk) begin
 002113         if (reset) begin
 002113             out <= '0;
 002113             sat <= 1'b0;
 825502         end else if (en) begin
 031756             out  <= clamped[DATA_W-1:0];  // INT8 (clamped in [0,127])
 031756             sat  <= sat_int;
                end
            end
        
            // Combinational hygiene: out never X after reset (checked every cycle).
 000001     always_comb begin
 000001         if (!reset && $isunknown(out))
                    $error("post_process: X detected on out");
            end
        
        endmodule
        
