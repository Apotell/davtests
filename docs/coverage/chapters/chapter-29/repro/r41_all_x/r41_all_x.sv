primitive allx_seq (q, a, b);
  output q;
  reg q;
  input a, b;
  table
    x x : ? : 1;   // ILLEGAL: all inputs x and the output is not x
  endtable
endprimitive
primitive allx_q (o, a, b);
  output o;
  input a, b;
  table
    ? ? : 1;   // ILLEGAL (interpretation): ? covers all inputs x, and the output is 1
  endtable
endprimitive
primitive allx_ok (o, a, b);   // CONTROL: all inputs x give x
  output o;
  input a, b;
  table
    x x : x;
    0 0 : 0;
  endtable
endprimitive
