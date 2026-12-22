module top;
  logic clk, a, b;
  a1: assert property (@(posedge clk) a[*0]);
  a2: assert property (@(posedge clk) (1'b1) intersect (1'b1 ##1 1'b1));
  a3: assert property (@(posedge clk) a[*0] |-> b);
  a4: assert property (@(posedge clk) a[*0:1] ##1 b);
endmodule
