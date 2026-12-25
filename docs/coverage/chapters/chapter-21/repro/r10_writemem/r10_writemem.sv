module top;
  logic [7:0] mem [0:15];
  int x;
  initial begin
    $writememb("o.mem", mem);          // legal (control)
    $writememh("o.mem", mem, 0, 7);    // legal (control)
    $writememb("o.mem");               // illegal: the memory is required
    $writememh("o.mem", mem, 0, 7, 9); // illegal: at most start and finish addresses
    $writememb("o.mem", x);            // illegal: the memory is an unpacked array
  end
endmodule
