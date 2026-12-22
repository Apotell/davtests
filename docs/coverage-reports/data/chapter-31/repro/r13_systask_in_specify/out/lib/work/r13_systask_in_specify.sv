module m(input clk, input d);
  specify
    $setup(d, posedge clk, 1);
    $display("x");
  endspecify
endmodule
