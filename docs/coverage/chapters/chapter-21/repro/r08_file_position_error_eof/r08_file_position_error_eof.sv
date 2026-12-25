module top;
  int fd;
  int c;
  string s;
  initial begin
    c = $ftell(fd);           // legal (control)
    c = $fseek(fd, 0, 0);     // legal (control)
    c = $rewind(fd);          // legal (control)
    c = $ferror(fd, s);       // legal (control)
    c = $feof(fd);            // legal (control)
    $fflush(fd);              // legal (control)
    $fflush;                  // legal: no argument (control)
    c = $ftell();             // illegal: the descriptor is required
    c = $fseek(fd, 1);        // illegal: three arguments
    c = $rewind();            // illegal: the descriptor is required
    c = $ferror(fd);          // illegal: descriptor and string
    c = $feof();              // illegal: the descriptor is required
    $fflush(fd, fd);          // illegal: at most one argument
  end
endmodule
