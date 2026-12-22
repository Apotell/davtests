module m(input logic [7:0] a);
endmodule
module top;
  logic [7:0] a8;
  logic [3:0] a;
  m u1(.a(a8));
  m u2(.a);
  m u3(.*);
endmodule
