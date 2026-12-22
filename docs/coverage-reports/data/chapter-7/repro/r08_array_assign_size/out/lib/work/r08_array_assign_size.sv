module top;
  int A[10:1];
  int B[10];
  int C[8];
  initial begin
    A = B; // control: 10 elements each, legal
    A = C; // 7.6 example: type check error, different sizes
  end
endmodule
