module top;
  logic clk, a, b;
  sequence s3(x, y); x ##1 y; endsequence
  sequence s4(int n); a ##[1:n] b; endsequence
  a1: assert property (@(posedge clk) s3(a));
  a2: assert property (@(posedge clk) s4($));
  a3: assert property (@(posedge clk) s3(a, b));
endmodule
