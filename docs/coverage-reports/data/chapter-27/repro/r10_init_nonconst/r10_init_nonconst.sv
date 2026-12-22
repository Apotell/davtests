module m;
  genvar i;
  int s = 1;
  for (i = 1; i < 4; i = i + 1) begin : ok
  end
  for (i = s; i < 4; i = i + 1) begin : b
  end
endmodule
