primitive ctl (o, a, b);   // control: legal combinational UDP
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
primitive many_in (o, a, b);
  output o;
  input a, b;
  table
    0 0 1 : 1;   // ILLEGAL: three input fields of two
  endtable
endprimitive
