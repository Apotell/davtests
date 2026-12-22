module top;
  int fd;
  int c;
  string s;
  initial begin
    c = $fgetc(fd);           // legal (control)
    c = $ungetc(1, fd);       // legal (control)
    c = $fgets(s, fd);        // legal (control)
    c = $fscanf(fd, "%d", c); // legal (control)
    c = $sscanf(s, "%d", c);  // legal (control)
    c = $fread(c, fd);        // legal (control)
    c = $fgetc();             // illegal: the descriptor is required
    c = $fgetc(fd, 1);        // illegal: one argument
    c = $ungetc(1);           // illegal: two arguments
    c = $fgets(s);            // illegal: two arguments
    c = $fscanf(fd);          // illegal: descriptor and format
    c = $sscanf(s);           // illegal: string and format
    c = $fread(c);            // illegal: destination and descriptor
  end
endmodule
