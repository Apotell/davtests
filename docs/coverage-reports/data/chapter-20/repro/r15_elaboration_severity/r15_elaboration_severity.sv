module test #(N = 1) (input [N-1:0] in, output [N-1:0] out);
  if ((N < 1) || (N > 8))
    $error("Parameter N has an invalid value of %0d", N); // 3 legal: in a generate
  $info("N is %0d", N);                    // 4 legal: outside procedural code
  $warning;                                // 5 legal
  logic v;
  $info("v is %0d", v);                    // 7 illegal: v is not a constant expression
  $fatal(3, "bad finish number");          // 8 illegal: finish_number is 0, 1 or 2
  assign out = in;
endmodule
module top;
  logic [8:0] i, o;
  test #(.N(9)) t (.in(i), .out(o));
endmodule
