primitive init_ok1 (q, s, r);   // CONTROL: initial 1'b1
  output q;
  reg q;
  input s, r;
  initial q = 1'b1;
  table
    1 0 : ? : 1;
    0 1 : ? : 0;
  endtable
endprimitive
primitive init_ok2 (output reg q, input s, r);   // CONTROL: initial 0 (decimal) and 1'bx forms
  initial q = 0;
  table
    1 0 : ? : 1;
    0 1 : ? : 0;
  endtable
endprimitive
primitive init_ok3 (output reg q, input s, r);   // CONTROL: initial 1'bX
  initial q = 1'bX;
  table
    1 0 : ? : 1;
    0 1 : ? : 0;
  endtable
endprimitive
primitive init_wide (output reg q, input s, r);   // initial value wider than one bit
  initial q = 2'b01;   // ILLEGAL: not a single-bit literal
  table
    1 0 : ? : 1;
  endtable
endprimitive
primitive init_z (output reg q, input s, r);
  initial q = 1'bz;   // ILLEGAL: z is not supported
  table
    1 0 : ? : 1;
  endtable
endprimitive
primitive init_num (output reg q, input s, r);
  initial q = 5;   // ILLEGAL: not 0 or 1
  table
    1 0 : ? : 1;
  endtable
endprimitive
