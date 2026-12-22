module top(input logic clk);
  wire [31:0] a;
  always @(posedge clk) a = 23;
  always @(posedge clk) a[3:0] = 4'h1;
  always @(posedge clk) a[1] = 1'b1;
endmodule
