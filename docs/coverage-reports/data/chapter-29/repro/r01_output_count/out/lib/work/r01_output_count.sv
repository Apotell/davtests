primitive ctl (o, a, b);   // control: legal combinational UDP
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
primitive two_out (o1, o2, a);   // ILLEGAL: two outputs
  output o1;
  output o2;
  input a;
  table
    0 : 0;
  endtable
endprimitive
