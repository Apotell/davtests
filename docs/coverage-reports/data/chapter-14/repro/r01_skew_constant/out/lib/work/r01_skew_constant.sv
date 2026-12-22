module top(input logic clk, input logic a, b, c, d);
  parameter int P = 2;
  int n = 1;
  clocking cb @(posedge clk);
    input #(n) a;
    input #(-2) b;
    input #P c;
    input #1step d;
  endclocking
endmodule
