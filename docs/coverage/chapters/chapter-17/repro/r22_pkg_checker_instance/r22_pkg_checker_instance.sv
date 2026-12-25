package p;
  checker c_pkg(logic a, logic clk);
    a1: assert property (@(posedge clk) a);
  endchecker
endpackage
module top(input logic clk);
  import p::*;
  logic b;
  c_pkg i_imp(b, clk);
endmodule
