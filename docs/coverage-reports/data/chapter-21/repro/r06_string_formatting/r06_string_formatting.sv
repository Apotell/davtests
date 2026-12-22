module top;
  int a;
  string s;
  logic [63:0] v;
  initial begin
    $swrite(s, "x=%d", a);    // legal (control)
    $sformat(s, "x=%d", a);   // legal (control)
    s = $sformatf("x=%d", a); // legal (control)
    $sformat(s);              // illegal: the format argument is required
    $sformat(1, "x");         // illegal: the output argument is a variable
    $swrite();                // illegal: the output variable is required
    s = $sformatf();          // illegal: the format argument is required
    $sformat(s, "%d");        // compile-time error permitted: format needs an argument
  end
endmodule
