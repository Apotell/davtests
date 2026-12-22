checker c_fn(logic a, logic clk);
  rand bit r;
  function automatic bit f_ok(logic i); return !i; endfunction
  function automatic bit f_rv(logic i); rand bit t; t = i; return t; endfunction
  function automatic bit f_rp(rand logic i); return i; endfunction
  a1: assert property (@(posedge clk) f_ok(a) || r);
endchecker
module top(input logic clk);
  logic a;
  c_fn i1(a, clk);
endmodule
