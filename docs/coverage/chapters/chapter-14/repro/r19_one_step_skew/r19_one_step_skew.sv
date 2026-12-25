module top(input logic clk, input logic d);
  clocking cb @(posedge clk);
    input #1step d;
  endclocking
endmodule
