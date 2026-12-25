module m #(parameter W = 1); endmodule
module top; m u1(); m u2(); endmodule
config cfg;
  design lib1.top;
  design lib1.m;
  default liblist lib1;
endconfig
