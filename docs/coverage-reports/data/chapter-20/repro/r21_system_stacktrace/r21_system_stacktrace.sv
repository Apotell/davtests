module top;
  int r;
  string trace;
  initial begin
    $system("echo hi");   // 5 legal: as a task
    r = $system("echo");  // 6 legal: as a function
    $system();            // 7 legal: the command is optional
    $stacktrace;          // 8 legal: as a task
    trace = $stacktrace;  // 9 legal: as a function
  end
endmodule
