module top;
  int fd;
  int mcd;
  initial begin
    fd = $fopen("a.txt", "w");  // legal (control)
    mcd = $fopen("a.txt");      // legal (control)
    $fclose(fd);                // legal (control)
    fd = $fopen();              // illegal: filename is required
    fd = $fopen("a", "w", 1);   // illegal: at most filename and type
    $fclose();                  // illegal: a descriptor is required
    $fclose(fd, mcd);           // illegal: one argument
    fd = $fopen("a.txt", "q");  // illegal: "q" is not one of the types of Table 21-6
  end
endmodule
