primitive ctl (o, a, b);   // control: legal combinational UDP
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
primitive no_decl (o, a, b);   // ILLEGAL: port b has no declaration
  output o;
  input a;
  table
    0 0 : 0;
  endtable
endprimitive
primitive no_out_decl (o, a);   // ILLEGAL: the output has no declaration
  input a;
  table
    0 : 0;
  endtable
endprimitive
