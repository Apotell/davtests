module m #(parameter W = 1); endmodule
module top; m u1(); m u2(); endmodule
config cfg2;
  design lib1.top;
endconfig
config cfg;
  design lib1.cfg2;
endconfig
