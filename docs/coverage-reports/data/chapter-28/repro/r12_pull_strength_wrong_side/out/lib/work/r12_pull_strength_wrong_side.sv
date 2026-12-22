module top;
  wire o;
  pullup (strong0) g1 (o);
  pulldown (strong1) g2 (o);
  pullup (highz1) g3 (o);
endmodule
