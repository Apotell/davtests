module top;
  int fd;
  int c;
  int arr [2];
  string s;
  initial begin
    c = $fscanf(fd, "%d", c);   // legal (control)
    c = $sscanf(s, "%d", c);    // legal (control)
    c = $fscanf(fd, "%d", arr); // illegal: %d with an unpacked aggregate
    c = $sscanf(s, "%d", arr);  // illegal: %d with an unpacked aggregate
  end
endmodule
