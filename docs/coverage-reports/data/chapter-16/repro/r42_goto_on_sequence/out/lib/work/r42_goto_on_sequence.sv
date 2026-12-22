module top;
  logic clk, a, b, c;
  sequence s_goto; (a ##1 b)[->2] ##1 c; endsequence
endmodule
