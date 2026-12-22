module top;
  logic clk, a, b, c;
  sequence s_nonc; int x; (a, x = 1)[=2] ##1 c; endsequence
  sequence s_ok; int x; a[->2] ##1 (b, x = 1) ##1 c[=1:2]; endsequence
  a1: assert property (@(posedge clk) s_ok);
endmodule
