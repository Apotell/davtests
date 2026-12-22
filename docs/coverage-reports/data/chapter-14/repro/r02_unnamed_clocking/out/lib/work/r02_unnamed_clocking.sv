module top(input logic clk, input logic a);
  clocking @(posedge clk);
    input a;
  endclocking
endmodule
module m2(input logic clk, input logic a);
  default clocking @(posedge clk);
    input a;
  endclocking
endmodule
