module s1(input wire a);
  assign a = 1'b1;
endmodule
module s2(output wire o);
  wire w = o;
endmodule
module top;
  wire x, y;
  s1 u1(x);
  s2 u2(y);
endmodule
