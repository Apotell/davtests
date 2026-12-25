module top;
  logic clk, a, b, stop;
  sequence s; @(posedge clk) a ##1 b; endsequence
  a1: assert property (@(posedge clk) accept_on (s.triggered) a |=> b);
  a2: assert property (@(posedge clk) reject_on (s.matched) a |=> b);
  a3: assert property (@(posedge clk) sync_accept_on ($rose(stop)) a |=> b);
  a4: assert property (@(posedge clk) accept_on (stop) a |=> b);
endmodule
