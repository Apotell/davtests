module top(input logic clk);
  if (1) begin : g
    default clocking cb @(posedge clk); endclocking
    initial ##1;
  end
  initial ##1;
endmodule
