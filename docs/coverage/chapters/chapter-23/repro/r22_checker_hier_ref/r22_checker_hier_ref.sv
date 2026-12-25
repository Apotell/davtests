checker chk(logic c);
  int v;
endchecker
module top;
  logic clk;
  int r;
  chk c1(clk);
  initial r = c1.v;
endmodule
