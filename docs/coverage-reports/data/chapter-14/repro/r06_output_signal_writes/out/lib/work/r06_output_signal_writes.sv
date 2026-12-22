module top(input logic clk, input logic r);
  logic d1, d2, d3, d4, d5;
  clocking cb @(posedge clk);
    output d1, d2, d3, d4, d5;
  endclocking
  assign d1 = r;
  buf (d2, r);
  initial assign d3 = r;
  initial force d4 = r;
  always @(posedge clk) d5 <= r;
endmodule
