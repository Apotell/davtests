primitive ctl (o, a, b);   // control: legal combinational UDP
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
primitive dash_in_combinational (o, a);
  output o;
  input a;
  table
    0 : -;   // ILLEGAL: - is only for a sequential UDP
  endtable
endprimitive
