module top;
  wire o;
  pullup #1 g1 (o);
  pulldown #(1, 2) g2 (o);
endmodule
