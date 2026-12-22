module m #(parameter W = 1); endmodule
module top; m u1(); m u2(); endmodule
config cfg;
  design lib1.top;
  default liblist lib1;
  default liblist lib1;
endconfig
