primitive ctl (o, a, b);   // control: legal combinational UDP
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
primitive out_list (output o1, o2, input a);   // ILLEGAL: two outputs in one declaration
  table
    0 : 0;
  endtable
endprimitive
