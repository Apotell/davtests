module top;
  wire o, a, c;
  bufif1 #(1, 2, 3, 4) g1 (o, a, c);
endmodule
