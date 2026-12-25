module top;
  task automatic rd(int j = 0, int k, int data = 1); endtask
  initial begin
    rd(0, 5);
    rd( , 5);
    rd( , 5, );
    rd(1, 5, 2);
  end
endmodule
