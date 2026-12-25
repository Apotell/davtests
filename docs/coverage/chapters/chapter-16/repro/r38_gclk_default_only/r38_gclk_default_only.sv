module top;
  logic clk, a;
  default clocking @(posedge clk); endclocking
  a1: assert property ($future_gclk(a));
endmodule
