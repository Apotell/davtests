module top(input logic clk);
  always @($global_clock) ;
endmodule
module m2(input logic clk);
  global clocking gc @(posedge clk); endclocking
  always @($global_clock) ;
endmodule
