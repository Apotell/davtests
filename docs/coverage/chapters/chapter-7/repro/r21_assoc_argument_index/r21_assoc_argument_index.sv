module top;
  task t(int f[string]); endtask
  int s[string];
  int a[int];
  initial begin
    t(s); // control: same index type
    t(a); // 7.9.10: the index types differ
  end
endmodule
