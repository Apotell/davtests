module m #(parameter W = 1); endmodule
module top; m u1(); m u2(); endmodule
config cfg;
  default liblist lib1;
  design lib1.top;
endconfig
