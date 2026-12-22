module m;
  genvar i;
  int w;
  for (i = 0; i < 2; i = i + 1) begin : b
  end
  assign w = i;
endmodule
