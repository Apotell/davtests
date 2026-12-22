module m #(parameter W = 1); endmodule
module top; m u1(); m u2(); endmodule
config cfg;
  design lib1.top;
  instance top.u2 use #(.W(4));
  instance top.u1 use #(4);
endconfig
