primitive init_delay (output reg q, input s, r);
  initial #1 q = 1'b1;   // ILLEGAL: delays are not permitted
  table
    1 0 : ? : 1;
  endtable
endprimitive
