module top;
  logic [31:0] v;
  real r;
  logic [1:0] bad_bits;
  localparam int C = $countones(8'hF0);   // 5 legal: constant expression
  localparam bit O = $onehot(8'h10);      // 6 legal
  int n;
  initial begin
    n = $countbits(v, bad_bits[0], bad_bits[1]); // 9 legal: variable control bits
    n = $countbits(v, '1, '1);            // 10 legal: repeated control bit
    n = $countbits(r, '1);                // 11 illegal: real is not a bit-stream type
    n = $countones(r);                    // 12 illegal: same rule
    n = $countbits(v);                    // 13 illegal: at least one control bit
    n = $onehot(v, '1);                   // 14 illegal: one argument
  end
endmodule
