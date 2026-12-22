primitive ctl (o, a, b);   // control: legal combinational UDP
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
primitive transition_in_output (o, a);
  output o;
  input a;
  table
    0 : (01);   // ILLEGAL: a transition in the output field
  endtable
endprimitive
