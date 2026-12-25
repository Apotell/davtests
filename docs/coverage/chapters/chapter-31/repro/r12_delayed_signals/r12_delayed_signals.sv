module m(input clk, input d, output reg q);
  reg n;
  specify
    $setuphold(posedge clk, d, -3, 8, n, , , dclk, dd);
  endspecify
  always @(posedge dclk) q <= dd;
endmodule
