module m(input clk, input d);
  specify
    $setup(d, posedge clk, 1);
    $setup(d, posedge clk, -1);
  endspecify
endmodule
