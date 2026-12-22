module top;
  logic clk;
  int q;
  a1: assert property (@(posedge clk) q++ > 0);
endmodule
