primitive ctl (o, a, b);   // control: legal combinational UDP
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
primitive no_input (o);   // ILLEGAL: no input port, no input declaration
  output o;
  table
    : 0;
  endtable
endprimitive
