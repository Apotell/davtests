module m #(parameter int W = 1, parameter int D = 2) ();
endmodule
module top;
  m #(4, .D(8)) u1();
endmodule
