module m(input clk);
  specify
    $width(posedge clk, 5, 0);
    $width(clk, 5, 0);
  endspecify
endmodule
