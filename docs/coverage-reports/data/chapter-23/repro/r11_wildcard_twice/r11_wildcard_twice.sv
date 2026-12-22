module m(input a, b);
endmodule
module top;
  wire a, b;
  m u1(.*);
  m u2(.*, .a(b));
  m u3(.*, .*);
endmodule
