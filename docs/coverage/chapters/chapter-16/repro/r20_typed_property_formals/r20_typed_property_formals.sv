class C; endclass
module top;
  logic clk, a, b;
  property p_ante(property q); q |=> a; endproperty
  property p_cls(C h); a; endproperty
  property p_ok(property q); a |=> q; endproperty
  a1: assert property (@(posedge clk) p_ok(b));
endmodule
