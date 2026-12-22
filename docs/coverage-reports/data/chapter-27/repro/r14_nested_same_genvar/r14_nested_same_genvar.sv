module m;
  genvar i, j;
  for (i = 0; i < 5; i = i + 1) begin : ok
    for (j = 0; j < 5; j = j + 1) begin : inner
    end
  end
  for (i = 0; i < 5; i = i + 1) begin : a
    for (i = 0; i < 5; i = i + 1) begin : b
    end
  end
endmodule
