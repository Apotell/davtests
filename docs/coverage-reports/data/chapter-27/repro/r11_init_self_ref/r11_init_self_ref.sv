module m;
  genvar i;
  for (i = 0; i < 2; i = i + 1) begin : ok
  end
  for (i = i + 1; i < 2; i = i + 1) begin : b
  end
endmodule
