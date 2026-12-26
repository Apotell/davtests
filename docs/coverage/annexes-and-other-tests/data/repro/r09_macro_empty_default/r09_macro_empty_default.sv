// The default text of a macro argument may be empty, written "b=" (22.5.1), or a pair of parentheses.
`define FIRST(a=, b=1) b
`define SECOND(a=1, b=) a
`define PAIR(a=1, b=()) a
module control;
  int x = `FIRST();
  int y = `SECOND(2, 3);
endmodule

module finding;
  int x = `SECOND(2);
  int y = `PAIR(2);
endmodule
// Lines 11 and 12: HLC says that argument "b" is missing and has no default value
// Control: line 6, an empty default on the first argument works; line 7, all arguments are given
