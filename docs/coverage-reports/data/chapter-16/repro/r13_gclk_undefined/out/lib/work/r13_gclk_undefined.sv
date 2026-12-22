module top;
  logic clk, a;
  a1: assert property (@(posedge clk) $future_gclk(a));
  a2: assert property (@(posedge clk) $past_gclk(a));
endmodule
