module top;
  logic clk, a;
  default clocking @(posedge clk); endclocking
  property p_int(int c = $inferred_clock); a; endproperty
  property p_expr(x = !$inferred_disable); a; endproperty
  a1: assert property (@($inferred_clock) a);
  property p_ok(ck = $inferred_clock, r = $inferred_disable); @(ck) disable iff (r) a; endproperty
  a2: assert property (p_ok());
endmodule
