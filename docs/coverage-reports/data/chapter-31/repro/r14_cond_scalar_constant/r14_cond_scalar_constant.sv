module m(input clk, input d, input [1:0] en);
  specify
    $setup(d, posedge clk &&& (en == 1'b1), 1);
    $setup(d, posedge clk &&& (en == 2'b10), 1);
  endspecify
endmodule
