module top;
  int a;
  initial begin
    $display;                 // legal (control)
    $write;                   // legal (control)
    $monitoron;               // legal (control)
    $monitoroff;              // legal (control)
    $monitoron(1);            // illegal: Syntax 21-3 gives $monitoron no argument list
    $monitoroff(a);           // illegal: Syntax 21-3 gives $monitoroff no argument list
  end
endmodule
