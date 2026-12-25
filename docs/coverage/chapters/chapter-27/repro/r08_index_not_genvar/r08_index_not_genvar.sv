module m;
  genvar j;
  int k;
  for (j = 0; j < 2; j = j + 1) begin : ok
  end
  for (k = 0; k < 2; k = k + 1) begin : b
  end
endmodule
