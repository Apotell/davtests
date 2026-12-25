module top;
  logic [7:0] mem [0:15];
  int x;
  initial begin
    $readmemb("f.mem", mem);          // legal (control)
    $readmemh("f.mem", mem, 0, 7);    // legal (control)
    $readmemb("f.mem");               // illegal: the memory is required
    $readmemh("f.mem", mem, 0, 7, 9); // illegal: at most start and finish addresses
    $readmemb("f.mem", x);            // illegal: the memory is an unpacked array
  end
endmodule
