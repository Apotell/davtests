module m(input logic a = 1'b1, input logic b = 1'b0);
endmodule
module top;
  logic b;
  m u1(.a(), .b);
  m u2(.*);
  m u3(.a, .b);
  m u4(.a(1'b0), .b);
endmodule
