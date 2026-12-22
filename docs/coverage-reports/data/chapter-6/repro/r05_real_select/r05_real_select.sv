module top();
  real a = 0.5;
  shortreal s = 0.5;
  realtime t = 0.5;
  wire b, d, e;
  wire [1:0] c;
  assign b = a[2];
  assign c = a[1:0];
  assign d = s[0];
  assign e = t[0];
endmodule
