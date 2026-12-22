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
primitive paren_and_edge_symbol (q, clk, d);
  output q;
  reg q;
  input clk, d;
  table
    (01) r : 0 : 1;   // ILLEGAL: a transition and an edge symbol
  endtable
endprimitive
