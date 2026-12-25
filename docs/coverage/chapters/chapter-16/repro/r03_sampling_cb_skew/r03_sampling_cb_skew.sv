module top;
  logic clk, x;
  clocking cb @(posedge clk);
    input #2 x;
  endclocking
  a1: assert property (@(posedge clk) cb.x);
endmodule
