module top;
  logic clk, a;
  property p_ev(event ck); @(ck) a; endproperty
  a1: assert property (p_ev(posedge clk));
endmodule
