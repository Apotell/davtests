module m;
  genvar i, j;
  for (i = 0; i < 2; i = i + 1) begin : ok
  end
  for (i = 0; i < 2; j = j + 1) begin : b
  end
endmodule
