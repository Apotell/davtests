module top(input logic clk, input logic y);
  logic x, z;
  default clocking cb @(posedge clk); endclocking
  initial begin
    x <= ##1 y;
    ##1 z = y;
    ##0;
  end
endmodule
