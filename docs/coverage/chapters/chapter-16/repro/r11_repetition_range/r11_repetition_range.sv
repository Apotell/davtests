module top;
  logic clk, a, b;
  a1: assert property (@(posedge clk) a[*3:1] ##1 b);
  a2: assert property (@(posedge clk) a[->3:1] ##1 b);
  a3: assert property (@(posedge clk) a[=3:1] ##1 b);
  a4: assert property (@(posedge clk) a[*1:3] ##1 b);
endmodule
