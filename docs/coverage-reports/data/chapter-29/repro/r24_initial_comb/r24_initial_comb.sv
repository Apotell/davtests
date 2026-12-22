primitive init_comb (o, a);
  output o;
  input a;
  initial o = 1'b1;   // ILLEGAL: combinational UDP with an initial statement
  table
    0 : 0;
    1 : 1;
  endtable
endprimitive
