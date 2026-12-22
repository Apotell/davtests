primitive ctl (o, a, b);   // control: legal combinational UDP
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
primitive vec_in (o, a);   // ILLEGAL: vector input
  output o;
  input [3:0] a;
  table
    0 : 0;
  endtable
endprimitive
