module a;
  import "DPI-C" function int f1(input int x);
endmodule
module top;
  import "DPI-C" function int f1(input real x);
  a u();
endmodule
