logic sig_cu;
checker c_res(logic clk);
  a1: assert property (@(posedge clk) sig_cu);
  a2: assert property (@(posedge clk) sig_top);
endchecker
module top(input logic clk);
  logic sig_top;
  c_res i1(clk);
endmodule
