checker c_fn(logic a, logic clk);
  bit v, w, u, q;
  int cnt;
  function automatic bit f_out(input logic i, output bit o); o = i; return i; endfunction
  function bit f_side(logic i); cnt = cnt + 1; return i; endfunction
  function automatic bit f_ok(logic i); return !i; endfunction
  always_ff @(posedge clk) v <= f_out(a, q);
  always_ff @(posedge clk) w <= f_side(a);
  always_ff @(posedge clk) u <= f_ok(a);
endchecker
module top(input logic clk);
  logic a;
  c_fn i1(a, clk);
endmodule
