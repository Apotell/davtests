module top;
  task t3(a, b, output logic [15:0] u, v); endtask
  task t5(int x, y, ref z); endtask
  task t6;
    input a, b;
    inout c;
    output d, e;
  endtask
endmodule
