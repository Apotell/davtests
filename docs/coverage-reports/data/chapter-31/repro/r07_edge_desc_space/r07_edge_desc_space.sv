module m(input clk, input d);
  specify
    $setup(d, edge [01, 0x] clk, 1);
    $setup(d, edge [0 1] clk, 1);
  endspecify
endmodule
