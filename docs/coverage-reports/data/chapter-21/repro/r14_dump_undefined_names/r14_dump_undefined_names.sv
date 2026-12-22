module top;
  int a;
  string f = "a.vcd";
  initial begin
    $dumpvars(0, top);          // legal (control)
    $dumpvars(0, a);            // legal: a variable (control)
    $dumpvars(0, nosuch);       // illegal: neither a module nor a variable
    $dumpports(nosuch, f);      // illegal: not a module
    $dumpports(a, f);           // illegal: a variable is not a module
  end
endmodule
