package p;
  checker c_pkg(logic a, logic clk);
    a1: assert property (@(posedge clk) a);
  endchecker
endpackage
checker c_cu(logic a, logic clk);
  a1: assert property (@(posedge clk) a);
endchecker
module top(input logic clk);
  logic b;
  p::c_pkg i_pkg(b, clk);
  c_cu i_cu(b, clk);
endmodule
