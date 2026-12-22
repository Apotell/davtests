primitive ctl (o, a, b);   // control: legal combinational UDP
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
primitive vec_out (o, a);   // ILLEGAL: vector output
  output [1:0] o;
  input a;
  table
    0 : 0;
  endtable
endprimitive
