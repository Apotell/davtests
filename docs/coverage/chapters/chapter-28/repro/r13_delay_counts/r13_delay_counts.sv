module top;
  wire o, o1, a, b, c, n, p;
  and #1 g1 (o, a, b);
  and #(1, 2) g2 (o, a, b);
  and #(1:2:3, 4:5:6) g3 (o, a, b);
  buf #(1, 2) g4 (o, a);
  bufif1 #(1, 2, 3) g5 (o, a, c);
  nmos #(1, 2, 3) g6 (o, a, c);
  cmos #(1, 2, 3) g7 (o, a, n, p);
  tranif1 #(1, 2) g8 (a, b, c);
  and #0 g9 (o, a, b);
endmodule
