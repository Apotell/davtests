module top;
  task fun(int a[3:1][3:1]); endtask
  int b1[1:3][0:2];
  logic b2[3:1][3:1];
  event b3[3:1][3:1];
  int b4[3:1];
  int b5[3:1][4:1];
  initial begin
    fun(b1); // control: 7.7 OK, same type, dimension and size
    fun(b2); // 7.7 error: incompatible type
    fun(b3); // 7.7 error: incompatible type
    fun(b4); // 7.7 error: incompatible number of dimensions
    fun(b5); // 7.7 error: incompatible size (3 vs. 4)
  end
endmodule
