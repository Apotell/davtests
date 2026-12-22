checker check(logic clk);
  bit a;
  always_ff @(posedge clk) a <= !a;
endchecker
module top(input logic clk);
  bit y;
  check my_check(clk);
  wire x = my_check.a;
  always @(posedge clk) my_check.a = y;
endmodule
