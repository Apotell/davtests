module top();
  int i;
  logic [15:0] v;
  int c;
  initial c = type(i+3)'(v[15:0]);
endmodule
