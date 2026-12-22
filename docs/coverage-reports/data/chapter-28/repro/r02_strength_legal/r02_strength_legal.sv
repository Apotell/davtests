module top;
  wire o, a, b, c;
  and (strong0, strong1) g1 (o, a, b);
  and (strong1, strong0) g2 (o, a, b);
  nor (highz1, strong0) g3 (o, a, b);
  or (pull1, highz0) g4 (o, a, b);
  bufif1 (weak0, supply1) g5 (o, a, c);
  notif0 (supply0, weak1) #(1, 2, 3) g6 (o, a, c);
  nand (strong0, pull1) #2 g7 (o, a, b), g8 (o, a, c);
  pullup g9 (o);
  pullup (strong1) g10 (o);
  pullup (strong0, pull1) g11 (o);
  pulldown (pull0) g12 (o);
  pulldown (pull0, strong1) g13 (o);
endmodule
