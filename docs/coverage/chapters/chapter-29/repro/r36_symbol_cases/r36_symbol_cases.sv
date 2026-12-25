primitive sym_ok (q, clk, d);   // CONTROL: every symbol of Table 29-1 in a legal place, upper and lower case
  output q;
  reg q;
  input clk, d;
  table
    r 0 : ? : 0;
    R 1 : B : 1;
    f ? : 0 : -;
    F ? : 1 : -;
    p 0 : ? : 0;
    P 1 : ? : 1;
    n ? : ? : -;
    N ? : ? : -;
    * ? : ? : -;
    ? * : ? : -;
    (0?) 0 : b : 0;
    (x1) 1 : X : 1;
    ? ? : x : x;
  endtable
endprimitive
primitive sym_mux (o, c, a, b);   // CONTROL: the abbreviated multiplexer of 29.4
  output o;
  input c, a, b;
  table
    0 1 ? : 1;
    0 0 ? : 0;
    1 ? 1 : 1;
    1 ? 0 : 0;
    x 0 0 : 0;
    x 1 1 : 1;
  endtable
endprimitive
