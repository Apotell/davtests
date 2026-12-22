module top;
  int fd;
  int x;
  string s;
  initial begin
    $fgets(s, fd);            // legal: a function called as a statement (control)
    $fseek(fd, 0, 0);         // legal: a function called as a statement (control)
    x = $fclose(fd);          // illegal: $fclose is a task
    x = $fdisplay(fd);        // illegal: $fdisplay is a task
    x = $dumpfile("a.vcd");   // illegal: $dumpfile is a task
    x = $fflush();            // illegal: $fflush is a task
  end
endmodule
