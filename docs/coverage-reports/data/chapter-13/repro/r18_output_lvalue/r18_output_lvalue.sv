module top;
  task t(output int o); o = 1; endtask
  int a, b;
  initial begin
    t(a);
    t(a + b);
    t(5);
  end
endmodule
