module top;
  logic clk, a, b;
  sequence s_args(x); @(posedge clk) a ##1 x; endsequence
  initial wait (s_args(b).triggered);
endmodule
