module top;
  integer i;
  string s;
  initial begin
    if ($test$plusargs("A")) i = 1;           // legal (control)
    if ($value$plusargs("A=%d", i)) i = 2;    // legal (control)
    if ($value$plusargs("B=%s", s)) i = 3;    // legal (control)
    if ($test$plusargs()) i = 4;              // illegal: one argument
    if ($test$plusargs("A", "B")) i = 5;      // illegal: one argument
    if ($value$plusargs("A=%d")) i = 6;       // illegal: a destination variable is required
    if ($value$plusargs("A=%q", i)) i = 7;    // illegal: %q is not a valid format string
  end
endmodule
