module m;
  genvar i;
  int x;
  initial x = 5;
  for (i = 0; i < 2; i = i + 1) begin : b
    initial i = 5;
  end
endmodule
