// An escaped identifier ends with white space (5.6.1): a space, a tab or a newline.
module control;
  wire \abc ;
  assign \abc = 1;
endmodule

module finding;
  wire \abc
    ;
  wire \def	;
endmodule
// Line 8 ends the name with a newline, line 10 with a tab: HLC reports a syntax error for both
// Control: the name on lines 3 and 4 ends with a space and gets no message
