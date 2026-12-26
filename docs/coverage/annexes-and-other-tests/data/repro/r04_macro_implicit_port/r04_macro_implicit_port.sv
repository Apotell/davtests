// A .name or .* port connection (23.3.2.3, 23.3.2.4) in a macro that is defined above the declaration of the signals.
module sub(input clk, input d);
endmodule

module control(input clk, input d);
`define BELOW(num) sub u``num (.clk, .d(d));
  `BELOW(1)
  sub u2 (.clk, .d(d));
  sub u3 (.*);
endmodule

`define ABOVE(num) sub u``num (.clk, .d(d));
`define ABOVE_ALL(num) sub u``num (.*);
module finding(input clk, input d);
  `ABOVE(1)
  `ABOVE_ALL(2)
endmodule

module finding_inside;
`define INSIDE(num) sub u``num (.clk, .d(d));
  wire clk, d;
  `INSIDE(1)
endmodule
// clk and d are declared before each use, but HLC reports CP3202 at lines 12, 13 and 20, the text of the macros
// Control: the macro of line 6 stands after the port declarations of line 5, and gets no message
