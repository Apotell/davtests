primitive ctl (o, a, b);   // control: legal combinational UDP
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
primitive out_last (a, b, o);   // ILLEGAL: the output is not the first port
  input a, b;
  output o;
  table
    0 0 : 0;
  endtable
endprimitive
