module top;
  logic clk, a, b, rst1, rst2;
  default disable iff rst1;
  default disable iff rst2;
  a1: assert property (@(posedge clk) a |=> b);
endmodule
