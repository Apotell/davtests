primitive ctl (o, a, b);   // control: legal combinational UDP
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
extern primitive ext_ansi (output o, input a);   // CONTROL: extern ANSI declaration, legal in Syntax 29-1
