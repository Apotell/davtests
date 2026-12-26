// A macro is expanded "by substituting each formal argument" (22.5.1). In $display the word display is no argument:
// "A name following the $ is interpreted as a system task or a system function" (5.6.3).
`define CONTROL(text) $display(text);
module control;
  initial `CONTROL("a")
endmodule

`define FINDING(display) $display(display);
module finding;
  initial `FINDING("a")
endmodule
// Line 10: HLC replaces both words and reads $"a"("a"), which is a syntax error (interpretation)
// Control: line 5, the same macro with another argument name is accepted
