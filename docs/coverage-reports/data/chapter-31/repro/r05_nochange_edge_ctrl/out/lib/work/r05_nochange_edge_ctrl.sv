module m(input clk, input d);
  specify
    $nochange(posedge clk, d, 0, 0);
    $nochange(edge [01] clk, d, 0, 0);
  endspecify
endmodule
