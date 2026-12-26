// White space "shall contain the characters for spaces, tabs, newlines, formfeeds, and end of file" (5.3).
module control;
	wire a;
endmodule

module finding;
  wire a;
endmodule
// Line 7 starts with a form feed: HLC reports a syntax error
// Control: line 3 starts with a tab
