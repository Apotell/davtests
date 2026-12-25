module top;
  nettype logic nt1;
  nettype logic nt2;
  nt1 a1, b1;
  nt2 a2;
  wire w;
  tran g1 (a1, b1);
  tran g2 (a1, a2);
  tran g3 (a1, w);
  rtran g4 (a1, b1);
endmodule
