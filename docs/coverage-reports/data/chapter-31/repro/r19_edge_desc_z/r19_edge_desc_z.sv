module m(input clk, input d);
  specify
    $setup(d, edge [10, 1z] clk, 1);
    $setup(d, edge [z0] clk, 1);
  endspecify
endmodule
