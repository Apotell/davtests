primitive init_nonout (q, s, r);
  output q;
  reg q;
  input s, r;
  reg x;
  initial x = 1'b1;   // ILLEGAL: assigns a reg that is not the output
  table
    1 0 : ? : 1;
  endtable
endprimitive
