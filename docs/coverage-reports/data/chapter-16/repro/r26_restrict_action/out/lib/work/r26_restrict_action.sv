module top;
  logic clk, a;
  r1: restrict property (@(posedge clk) a) else $error("x");
endmodule
