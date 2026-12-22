module top(input logic clk, input logic y);
  logic x;
  default clocking cb @(posedge clk); endclocking
  initial x = ##1 y;
endmodule
