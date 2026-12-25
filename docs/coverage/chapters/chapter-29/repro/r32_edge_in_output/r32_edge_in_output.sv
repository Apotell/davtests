primitive ctl (o, a, b);   // control: legal combinational UDP
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
primitive edge_in_output (o, a);
  output o;
  input a;
  table
    0 : r;   // ILLEGAL: an edge symbol in the output field
  endtable
endprimitive
