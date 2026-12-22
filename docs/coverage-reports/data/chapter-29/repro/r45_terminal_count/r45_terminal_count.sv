primitive ctl4 (o, a, b);
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
module top;
  logic a, b;
  wire y1, y2, y3;
  ctl4 i1 (y1, a, b);      // CONTROL: three terminals
  ctl4 i2 (y2, a);         // ILLEGAL (interpretation): too few terminals
  ctl4 i3 (y3, a, b, a);   // ILLEGAL (interpretation): too many terminals
endmodule
