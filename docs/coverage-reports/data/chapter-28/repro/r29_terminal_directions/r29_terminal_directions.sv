module top;
  wire o, o1, o2, o3, a, b, c;
  not g1 (o1, o2, a);
  buf g2 (o1, o2, o3, a);
  tran g3 (a, b);
  rtranif1 g4 (a, b, c);
  not g5 (o1, a);
  bufif1 g6 (o, a, c);
endmodule
