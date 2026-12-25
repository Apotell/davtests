module top;
  logic clk, a, b, c;
  global clocking @(posedge clk); endclocking
  sequence s; int x; (a, x = 1) ##1 b; endsequence
  a1: assert property (@(posedge clk) $future_gclk(a || $rising_gclk(b)));
  a2: assert property (@(posedge clk) s |=> $future_gclk(c));
  a3: assert property (@(posedge clk) a) else $display("%b", $future_gclk(b));
  a4: assert property (@(posedge clk) a |=> $future_gclk(b));
endmodule
