primitive ctl (o, a, b);   // control: legal combinational UDP
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
primitive few_in (o, a, b);
  output o;
  input a, b;
  table
    0 : 1;   // ILLEGAL: one input field of two
  endtable
endprimitive
