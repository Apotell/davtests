module top(input logic clk);
  task t;
    clocking cb @(posedge clk); endclocking
  endtask
endmodule
