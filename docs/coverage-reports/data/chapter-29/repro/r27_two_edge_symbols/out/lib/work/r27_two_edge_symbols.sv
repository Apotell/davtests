primitive one_tr (q, clk, d);   // CONTROL: one transition per row
  output q;
  reg q;
  input clk, d;
  table
    (01) 0 : ? : 0;
    (01) 1 : ? : 1;
    r 0 : ? : -;
    ? (??) : ? : -;
  endtable
endprimitive
primitive two_edge_symbols (q, clk, d);
  output q;
  reg q;
  input clk, d;
  table
    r f : 0 : 1;   // ILLEGAL: two edge symbols
  endtable
endprimitive
