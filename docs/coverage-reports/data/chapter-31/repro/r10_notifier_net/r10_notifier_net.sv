module m(input clk, input d);
  reg n;
  wire w;
  specify
    $setup(d, posedge clk, 1, n);
    $setup(d, posedge clk, 1, w);
  endspecify
endmodule
