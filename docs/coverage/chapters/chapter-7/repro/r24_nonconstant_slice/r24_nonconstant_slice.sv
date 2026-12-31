module top;
  int A[0:7];
  int B[0:1];
  int i, j;
  initial begin
    B = A[2:3]; // control: constant slice
    B = A[i:j]; // 7.4.5: the size of a slice shall be constant
  end
endmodule
