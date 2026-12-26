// The seventh argument of $setuphold, the timecheck condition (31.3.3), gives model errors.
// Without module finding, this file gets no message.
module control(input clk, d, en);
  reg n;
  wire dclk, dd;
  specify
    $setuphold(posedge clk, d, 1, 1, n, en);
    $setuphold(posedge clk, d, 1, 1, n, , , dclk, dd);
  endspecify
endmodule

module finding(input clk, d, en);
  reg n;
  specify
    $setuphold(posedge clk, d, 1, 1, n, en, en);
  endspecify
endmodule
