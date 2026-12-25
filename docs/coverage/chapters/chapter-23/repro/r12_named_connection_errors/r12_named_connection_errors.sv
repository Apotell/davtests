module m(input a, output o, inout e);
endmodule
module top;
  wire a, b, c, d, e;
  m u1(.a(a), .o(c), .e(e));
  m u2(.a(a), .zz(b), .o(c), .e(e));
  m u3(.a(a), .a(b), .o(c), .e(e));
  m u4(.o(c), .o(d), .a(a), .e(e));
endmodule
