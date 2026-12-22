extern module a(input x, output y);
module a(input x, output y);
  assign y = x;
endmodule
extern module b(input x, output y);
module b(input x);
endmodule
extern module c #(parameter int W = 1) (input [W-1:0] x);
module c(.*);
endmodule
module top;
  wire w1, w2, w3;
  a u1(w1, w2);
  c u2(w3);
endmodule
