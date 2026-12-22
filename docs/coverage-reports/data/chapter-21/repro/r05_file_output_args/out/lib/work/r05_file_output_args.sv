module top;
  int fd;
  initial begin
    $fdisplay(fd);            // legal: the argument list after the descriptor is optional (control)
    $fwrite(fd, "x");         // legal (control)
    $fdisplay();              // illegal: the descriptor is required
    $fwrite();                // illegal: the descriptor is required
    $fmonitor();              // illegal: the descriptor is required
    $fstrobe();               // illegal: the descriptor is required
  end
endmodule
