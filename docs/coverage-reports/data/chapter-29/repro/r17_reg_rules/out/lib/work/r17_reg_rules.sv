primitive seq_noreg (q, clk, d);   // ILLEGAL: sequential UDP without a reg declaration
  output q;
  input clk, d;
  table
    (01) 0 : ? : 0;
    (01) 1 : ? : 1;
  endtable
endprimitive
primitive comb_reg (o, a, b);   // ILLEGAL: combinational UDP with a reg declaration
  output o;
  reg o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
primitive comb_ansi_reg (output reg o, input a, b);   // ILLEGAL: combinational UDP, output reg in the header
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
primitive seq_ok1 (q, clk, d);   // CONTROL: sequential, reg declared apart
  output q;
  reg q;
  input clk, d;
  table
    (01) 0 : ? : 0;
    (01) 1 : ? : 1;
  endtable
endprimitive
primitive seq_ok2 (output reg q, input clk, d);   // CONTROL: sequential, reg in the header
  table
    (01) 0 : ? : 0;
    (01) 1 : ? : 1;
  endtable
endprimitive
primitive seq_ok3 (output reg q = 1'b0, input clk, d);   // CONTROL: reg with a value in the header
  table
    (01) 0 : ? : 0;
    (01) 1 : ? : 1;
  endtable
endprimitive
