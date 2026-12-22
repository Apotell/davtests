module top;
  task automatic rd(int j = 0, int k, int data = 1); endtask
  initial begin
    rd(0, 5);
    rd();
    rd(1, , 7);
  end
  task t2(output o = b); endtask
  task t4;
    input int x = 1;
  endtask
endmodule
