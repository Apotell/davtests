module top;
  wire a, b, c, d;
  and (1'b0, a, b);
  not (a + b, c);
  tran (1'b0, a);
  bufif1 (a & b, c, d);
  buf (c, a);
endmodule
