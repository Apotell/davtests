primitive ctl (o, a, b);   // control: legal combinational UDP
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
extern primitive ext_form (o, a);   // legal in Syntax 29-1: extern, non-ANSI header
