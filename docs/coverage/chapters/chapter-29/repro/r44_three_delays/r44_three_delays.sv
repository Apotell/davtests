primitive ctl3 (o, a, b);
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
module top;
  logic a, b;
  wire y1;
  ctl3 #(1, 2, 3) i1 (y1, a, b);   // ILLEGAL: only two delays may be specified
endmodule
