module m #(parameter W = 1); endmodule
module top; m u1(); m u2(); endmodule
config cfg;
  localparam P = 4;
  localparam Q = P + 1;
  design lib1.top;
  instance top.u1 use #(.W(Q));
endconfig
