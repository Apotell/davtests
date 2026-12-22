module m(input clk, input d);
  specify
    $setup(d, posedge clk, 1);
  endspecify
  initial $setup(d, posedge clk, 1);
endmodule
