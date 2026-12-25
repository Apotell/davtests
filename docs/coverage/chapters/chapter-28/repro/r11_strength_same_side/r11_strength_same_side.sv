module top;
  wire o, a, b;
  and (strong0, weak0) g1 (o, a, b);
  and (strong1, supply1) g2 (o, a, b);
endmodule
