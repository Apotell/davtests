module m(input clk, input d);
  specify
    $setup(d, edge [10, 1x] clk, 1);
    $setup(d, edge [x1] clk, 1);
  endspecify
endmodule
