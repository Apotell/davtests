module m(input clk, input d, input w);
  specify
    specparam tSU = 2;
    $setup(d, posedge clk, tSU);
    $setup(d, posedge clk, w);
  endspecify
endmodule
