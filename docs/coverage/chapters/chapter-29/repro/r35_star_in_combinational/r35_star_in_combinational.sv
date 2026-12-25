primitive ctl (o, a, b);   // control: legal combinational UDP
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
primitive star_in_combinational (o, a);
  output o;
  input a;
  table
    * : 1;   // ILLEGAL: a combinational UDP has no edge entries
  endtable
endprimitive
