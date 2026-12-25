primitive comb10 (o, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9);   // CONTROL: 10 inputs, combinational
  output o;
  input a0, a1, a2, a3, a4, a5, a6, a7, a8, a9;
  table
    0 0 0 0 0 0 0 0 0 0 : 0;
    1 1 1 1 1 1 1 1 1 1 : 1;
  endtable
endprimitive
primitive seq9 (q, a0, a1, a2, a3, a4, a5, a6, a7, a8);   // CONTROL: 9 inputs, sequential
  output q;
  reg q;
  input a0, a1, a2, a3, a4, a5, a6, a7, a8;
  table
    0 0 0 0 0 0 0 0 0 : ? : 0;
    1 1 1 1 1 1 1 1 1 : ? : 1;
  endtable
endprimitive
module top;
  logic y, q, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9;
  comb10 c (y, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9);
  seq9 s (q, a0, a1, a2, a3, a4, a5, a6, a7, a8);
endmodule
