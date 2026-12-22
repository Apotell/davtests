primitive ctl (o, a, b);   // control: legal combinational UDP
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
primitive no_end (o, a);   // ILLEGAL: endprimitive is missing
  output o;
  input a;
  table
    0 : 0;
  endtable
module m;
endmodule
