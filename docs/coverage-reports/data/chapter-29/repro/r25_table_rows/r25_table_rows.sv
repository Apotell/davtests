primitive ctl (o, a, b);   // control: legal combinational UDP
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
primitive row_z (o, a, b);
  output o;
  input a, b;
  table
    0 0 : 0;
    z 1 : 1;   // ILLEGAL: z in a table entry
  endtable
endprimitive
primitive row_zout (o, a, b);
  output o;
  input a, b;
  table
    0 0 : z;   // ILLEGAL: z in the output field
  endtable
endprimitive
primitive row_state_z (q, a, d);
  output q;
  reg q;
  input a, d;
  table
    1 0 : z : 0;   // ILLEGAL: z in the current state
  endtable
endprimitive
