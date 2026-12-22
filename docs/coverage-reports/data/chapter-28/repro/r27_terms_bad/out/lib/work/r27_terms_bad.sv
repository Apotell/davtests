module top;
  wire o, a, b, c, n;
  and (o);
  not (a);
  bufif1 (o, a);
  nmos (o, a);
  cmos (o, a, n);
  tran (a, b, c);
  tranif1 (a, b);
  pullup (a, b);
  and ();
endmodule
