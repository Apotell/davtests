primitive ctl (o, a, b);   // control: legal combinational UDP
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
primitive seq_nostate (q, clk, d);
  output q;
  reg q;
  input clk, d;
  table
    (01) 0 : 0;   // ILLEGAL: a sequential row without a current state field
  endtable
endprimitive
