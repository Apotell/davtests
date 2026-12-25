module top;
  int x;
  initial begin
    $my_task(1, x);
    x = $my_func(2);
    $My_Task;
  end
endmodule
