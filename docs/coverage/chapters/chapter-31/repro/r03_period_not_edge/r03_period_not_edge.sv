module m(input clk);
  specify
    $period(posedge clk, 10);
    $period(clk, 10);
  endspecify
endmodule
