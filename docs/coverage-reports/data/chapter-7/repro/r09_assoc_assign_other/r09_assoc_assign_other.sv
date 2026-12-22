module top;
  int a[int];
  int b[int];
  int f[4];
  int d[];
  initial begin
    b = a; // control: same index type, legal
    f = a; // 7.9.9: associative array assigned to a fixed-size array
    a = d; // 7.9.9: dynamic array assigned to an associative array
  end
endmodule
