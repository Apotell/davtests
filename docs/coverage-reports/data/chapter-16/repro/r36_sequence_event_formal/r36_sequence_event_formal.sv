module top;
  logic clk, a;
  sequence s_ev(event ev); @(ev) a; endsequence
  a1: assert property (s_ev(posedge clk));
endmodule
