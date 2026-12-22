module top;
  logic clk, a, b;
  bit k;
  sequence s; @(posedge clk) a ##1 b; endsequence
  sequence s_loc(local input int x); @(posedge clk) a ##1 (b == x); endsequence
  always @(posedge clk) k <= s.matched;
  initial wait (s_loc(1).triggered);
  sequence s_cyc; @(posedge clk) a ##1 s_cyc.triggered; endsequence
  initial wait (s.triggered);
endmodule
