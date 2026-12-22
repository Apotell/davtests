checker c_var(logic a, logic b, logic clk);
  bit v;
  initial v = 1'b0;
  bit w = 1'b0;
  rand bit y;
  always_comb y = a & b;
  rand bit z;
  always_ff @(posedge clk) z <= !z;
  rand const bit [5:0] idx;
  sequence s; @(posedge clk) a ##1 b; endsequence
  bit t;
  always_ff @(posedge clk) t <= s.triggered;
endchecker
module top(input logic clk);
  logic a, b;
  c_var i1(a, b, clk);
endmodule
