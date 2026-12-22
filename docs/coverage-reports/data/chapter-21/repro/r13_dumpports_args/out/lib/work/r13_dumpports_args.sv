module top;
  string f = "a.vcd";
  initial begin
    $dumpports(top, f);         // legal (control)
    $dumpports;                 // legal: all arguments are optional (control)
    $dumpportsoff(f);           // legal (control)
    $dumpportson(f);            // legal (control)
    $dumpportsall(f);           // legal (control)
    $dumpportslimit(100, f);    // legal (control)
    $dumpportsflush(f);         // legal (control)
    $dumpports("top", f);       // illegal: a string literal is not a module identifier
    $dumpportslimit();          // illegal: the file size is required
    $dumpportsoff(f, f);        // illegal: one argument
    $dumpportsall(f, f);        // illegal: one argument
  end
endmodule
