module top();
  real a = 0.5;
  shortreal s = 0.5;
  realtime t = 0.5;
  wire [3:0] v;
  wire w1, w2, w3, w4;
  assign w1 = v[a];
  assign w2 = v[s];
  assign w3 = v[t];
  assign w4 = v[a+:2];
  always @(posedge a) $display("a");
  always @(posedge s) $display("s");
  always @(posedge t) $display("t");
  always @(negedge a) $display("n");
  always @(edge a) $display("e");
endmodule
