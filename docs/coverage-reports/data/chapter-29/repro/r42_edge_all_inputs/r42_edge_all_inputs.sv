primitive edge_unspec (q, clk, d);   // legal: transitions that are not listed default to x
  output q;
  reg q;
  input clk, d;
  table
    (01) 0 : ? : 0;
    (01) 1 : ? : 1;
  endtable
endprimitive
primitive edge_srff (q, s, r);   // CONTROL: example 1 of 29.7
  output q;
  reg q;
  input s, r;
  initial q = 1'b1;
  table
    1 0 : ? : 1;
    f 0 : 1 : -;
    0 r : ? : 0;
    0 f : 0 : -;
    1 1 : ? : 0;
  endtable
endprimitive
primitive d_edge_ff (q, clock, data);   // CONTROL: the rising edge flip-flop of 29.6
  output q;
  reg q;
  input clock, data;
  table
    (01) 0 : ? : 0;
    (01) 1 : ? : 1;
    (0?) 1 : 1 : 1;
    (0?) 0 : 0 : 0;
    (?0) ? : ? : -;
    ? (??) : ? : -;
  endtable
endprimitive
primitive latch (q, ena_, data);   // CONTROL: the latch of 29.5
  output q;
  reg q;
  input ena_, data;
  table
    0 1 : ? : 1;
    0 0 : ? : 0;
    1 ? : ? : -;
  endtable
endprimitive
primitive jk_edge_ff (q, clock, j, k, preset, clear);   // CONTROL: level and edge entries mixed (29.9)
  output q;
  reg q;
  input clock, j, k, preset, clear;
  table
    ? ?? 01 : ? : 1;
    ? ?? *1 : 1 : 1;
    ? ?? 10 : ? : 0;
    ? ?? 1* : 0 : 0;
    r 00 00 : 0 : 1;
    r 00 11 : ? : -;
    r 01 11 : ? : 0;
    r 10 11 : ? : 1;
    r 11 11 : 0 : 1;
    r 11 11 : 1 : 0;
    f ?? ?? : ? : -;
    b *? ?? : ? : -;
    b ?* ?? : ? : -;
  endtable
endprimitive
