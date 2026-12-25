checker c_body(logic a, logic b, logic clk, logic rst);
  default clocking @(posedge clk); endclocking
  default disable iff rst;
  let both = a && b;
  sequence s; a ##1 b; endsequence
  property p; s |=> b; endproperty
  function automatic bit inv(logic i); return !i; endfunction
  bit v, w, x, y;
  covergroup cg @(posedge clk); coverpoint a; endgroup
  cg cg_i = new();
  d1: assert #0 (both || !both);
  a1: assert property (p);
  c1: cover property (s);
  assign v = inv(a);
  always_comb w = a | b;
  always_latch if (a) y <= b;
  always_ff @(posedge clk) begin if (a) x <= b; else x <= !b; end
  initial @(posedge clk);
  final $display("end");
endchecker
module top(input logic clk, rst);
  logic a, b;
  c_body i1(a, b, clk, rst);
endmodule
