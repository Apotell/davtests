module m(input clk, input d, input clr, input en, input [3:0] v, output q);
  reg n;
  specify
    $setup(d, posedge clk &&& en, 1, n);
    $hold(posedge clk, d &&& (en == 1'b1), 1, n);
    $setuphold(posedge clk, d, 1, 1, n, en, en, dclk, dd);
    $removal(posedge clr, posedge clk, 1, n);
    $recovery(posedge clr, posedge clk, 1, n);
    $recrem(posedge clr, posedge clk, 1, 1, n);
    $skew(posedge clk, d, 1, n);
    $timeskew(posedge clk, d, 1, n, 1, 1);
    $fullskew(posedge clk, d, 1, 2, n, 1, 1);
    $period(posedge clk, 10, n);
    $width(negedge clk, 5, 0, n);
    $nochange(posedge clk, d, 0, 0, n);
    $setup(v, edge [01, 10, 0x] clk, 1);
  endspecify
endmodule
