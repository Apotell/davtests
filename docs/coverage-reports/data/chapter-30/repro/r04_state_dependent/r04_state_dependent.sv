module top (input a, b, opcode, input [1:0] op2, input clk, input d, input reset, output out, output [3:0] o1, output q);
  specparam noninvrise = 1, noninvfall = 2;
  specify
    if (a) (b => out) = (3, 4);                    // 4 simple, one operand
    if (~b) (a => out) = (noninvrise, noninvfall); // 5 bitwise negation
    if (op2 == 2'b01) (a => o1[0]) = (5.6, 8.0);   // 6 equality
    if (a && !b || reset) (b *> o1) = 2;           // 7 logical operators
    if ({a, b} == 2'b10) (d *> o1) = 2;            // 8 concatenation
    if (&op2) (clk *> o1) = 2;                     // 9 reduction
    if (a ? b : d) (reset => out) = 2;             // 10 conditional operator
    if (!reset && !a) (posedge clk => (q +: d)) = (10, 8); // 11 edge-sensitive, state-dependent
    ifnone (a => out) = 7;                         // 12 ifnone
  endspecify
endmodule
