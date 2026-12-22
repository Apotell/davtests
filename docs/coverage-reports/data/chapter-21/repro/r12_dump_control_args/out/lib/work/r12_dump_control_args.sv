module top;
  int a;
  initial begin
    $dumpfile("a.vcd");       // legal (control)
    $dumpvars;                // legal (control)
    $dumpvars(0, top);        // legal (control)
    $dumpoff;                 // legal (control)
    $dumpon;                  // legal (control)
    $dumpall;                 // legal (control)
    $dumplimit(1000);         // legal (control)
    $dumpflush;               // legal (control)
    $dumpfile("a", "b");      // illegal: one argument
    $dumpoff(1);              // illegal: no argument
    $dumpon(1);               // illegal: no argument
    $dumpall(1);              // illegal: no argument
    $dumplimit();             // illegal: the file size is required
    $dumplimit(1, 2);         // illegal: one argument
    $dumpflush(1);            // illegal: no argument
  end
endmodule
