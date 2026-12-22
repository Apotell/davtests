module m(a[3:0], b);
  input [7:0] a;
  input b;
endmodule
module top;
  wire [3:0] x;
  wire y;
  m u1(x, y);
  m u2(.b(y), .a(x));
endmodule
