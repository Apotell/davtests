module top;
  logic clk, a, b, rst;
  sequence s; @(posedge clk) a ##1 b; endsequence
  property p_inner; @(posedge clk) disable iff (rst) a |=> b; endproperty
  a1: assert property (@(posedge clk) disable iff (s.matched) a |=> b);
  a2: assert property (@(posedge clk) disable iff ($rose(rst)) a |=> b);
  a3: assert property (@(posedge clk) disable iff (rst) p_inner);
  a4: assert property (@(posedge clk) not p_inner);
  a5: assert property (@(posedge clk) disable iff (rst) a |=> b);
  a6: assert property (@(posedge clk) disable iff ($rose(rst, @(posedge clk))) a |=> b);
endmodule
