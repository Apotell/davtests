module top;
  task automatic t(const ref int a);
    a = 1;
  endtask
  task automatic u(ref int b);
    b = 1;
  endtask
endmodule
