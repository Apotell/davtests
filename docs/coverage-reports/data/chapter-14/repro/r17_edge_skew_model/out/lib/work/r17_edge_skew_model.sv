module top(input logic clk, input logic a, b);
  logic c;
  clocking cb @(posedge clk);
    default input negedge output posedge;
    input posedge a;
    input #0 b;
    output negedge #1 c;
  endclocking
  clocking cb2 @(negedge clk);
    input a;
  endclocking
endmodule
