module top;
  import "DPI-C" task t(output int a);
  int x;
  initial x = t(x);
endmodule
