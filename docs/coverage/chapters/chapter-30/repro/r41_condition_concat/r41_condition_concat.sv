module top (input a, b, output out, out2);
  specify
    if (a) (a => out) = 1;                         // 3 control
    if ({a, b} == 2'b10) (b => out2) = 1;          // 4 concatenation operand (Table 30-1)
  endspecify
endmodule
