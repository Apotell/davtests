module top;
  logic clk0, clk1, sig0, sig1;
  sequence s_bad; @(posedge clk0) sig0 ##1 @(posedge clk1) sig1[*0:1]; endsequence
  sequence s_ok; @(posedge clk0) sig0 ##1 @(posedge clk1) sig1; endsequence
endmodule
