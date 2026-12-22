module top;
  wire [3:0] v, w;
  wire s, t, c;
  real r;
  logic l;
  bit bt;
  rtran g1 (s, t);
  rtran g2 (v[0], w[1]);
  rtranif1 g3 (s, t, c);
  rtranif0 g4 (v[1], w[2], l);
  tranif1 g5 (s, t, bt);
  tran g6 (v, w);
  rtran g7 (v, w);
  rtranif1 g8 (v, w, c);
  rtranif0 g9 (v, s, c);
  tranif1 g10 (s, t, r);
endmodule
