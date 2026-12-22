module m #(parameter int W = 1, parameter int D = 2, localparam int L = 3) ();
endmodule
module top;
  m #(4, 8) u1();
  m #(4, 8, 9) u2();
  m #(.W(1), .W(2)) u3();
  m #(.Z(1)) u4();
  m #(.L(1)) u5();
  m #(.W(1), .D(2)) u6();
endmodule
