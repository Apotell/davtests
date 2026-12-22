module top;
  int fd;
  int c;
  logic [7:0] mem [0:3];
  initial begin
    c = $fread(mem, fd);            // legal (control)
    c = $fread(mem, fd, 1);         // legal (control)
    c = $fread(mem, fd, 1, 2);      // legal (control)
    c = $fread(mem, fd, , 2);       // legal: start omitted (control)
    c = $fread(mem, fd, 1, 2, 3);   // illegal: at most start and count
  end
endmodule
