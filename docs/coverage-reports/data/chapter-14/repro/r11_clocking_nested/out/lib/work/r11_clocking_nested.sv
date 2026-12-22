module top(input logic clk);
  clocking c1 @(posedge clk);
    clocking c2 @(negedge clk); endclocking
  endclocking
endmodule
