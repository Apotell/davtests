checker c_ev(logic a, event ck);
  a1: assert property (@ck a);
endchecker
checker c_unt(logic a, untyped ck);
  a1: assert property (@ck a);
endchecker
module top(input logic clk);
  logic a;
  c_ev i1(a, posedge clk);
  c_unt i2(a, posedge clk);
endmodule
