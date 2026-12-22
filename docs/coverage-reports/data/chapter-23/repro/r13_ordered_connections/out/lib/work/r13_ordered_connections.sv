module m(input a, input b);
endmodule
module top;
  wire x, y, z;
  m u1(x, y);
  m u2(x, y, z);
  m u3(, y);
endmodule
