module top;
  logic clk, a, b;
  a1: assert property (@(posedge clk) a) else assert property (@(posedge clk) b);
  c1: cover property (@(posedge clk) a) assume property (@(posedge clk) b);
  a2: assert property (@(posedge clk) a) else assert (b);
endmodule
