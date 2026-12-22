module top;
  logic a, b, y1, y2, y3;
  use_first u1 (y1, a, b);   // CONTROL: instance before the definition
  ansi_form u2 (y2, a, b);
  star_form u3 (y3, a, b);
endmodule
primitive use_first (o, a, b);   // CONTROL: non-ANSI form, after the instance
  output o;
  input a, b;
  table
    0 0 : 0;
  endtable
endprimitive : use_first
(* keep *) primitive ansi_form (output o, input a, b);   // CONTROL: ANSI form with an attribute
  table
    1 1 : 1;
  endtable
endprimitive
primitive star_form (.*);   // CONTROL: Syntax 29-1 form with (.*)
  output o;
  input a, b;
  table
    1 1 : 1;
  endtable
endprimitive
