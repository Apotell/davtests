primitive init_block (output reg q, input s, r);
  initial begin q = 1'b1; end   // ILLEGAL: a block statement
  table
    1 0 : ? : 1;
  endtable
endprimitive
