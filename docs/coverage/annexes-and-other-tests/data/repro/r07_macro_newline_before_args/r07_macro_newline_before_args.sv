// White space is allowed between a macro name and the left parenthesis of its arguments (22.5.1).
`define SUM(a, b) ((a) + (b))
module control;
  int x = `SUM (1, 2);
endmodule

module finding;
  int x = `SUM
    (1, 2);
endmodule
// Line 8: with a newline in between, HLC says that the macro is used without parentheses
// Control: line 4, a space (or a tab) in between is accepted
