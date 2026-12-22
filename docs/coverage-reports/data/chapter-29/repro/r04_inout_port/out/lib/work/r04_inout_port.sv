primitive ctl (o, a, b);   // control: legal combinational UDP
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
primitive io_port (io, a);   // ILLEGAL: inout port
  inout io;
  input a;
  table
    0 : 0;
  endtable
endprimitive
