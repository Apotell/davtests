primitive conf_seq (q, clk, d);
  output q;
  reg q;
  input clk, d;
  table
    (01) 0 : ? : 0;
    (01) 0 : ? : 1;   // ILLEGAL: the same inputs and state give another output
  endtable
endprimitive
primitive conf_q (o, a, b);
  output o;
  input a, b;
  table
    0 ? : 0;
    0 1 : 1;   // ILLEGAL: 0 1 is also covered by 0 ? with output 0
  endtable
endprimitive
primitive conf_ok (o, a, b);   // CONTROL: the same row twice with the same output
  output o;
  input a, b;
  table
    0 1 : 1;
    0 1 : 1;
  endtable
endprimitive
