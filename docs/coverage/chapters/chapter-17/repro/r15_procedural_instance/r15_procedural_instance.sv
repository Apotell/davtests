checker c(logic a, logic clk);
  a1: assert property (@(posedge clk) a);
endchecker
module top(input logic clk);
  logic x;
  initial begin
    c i_init(x, clk);
  end
  always @(posedge clk) begin
    c i_alw(x, clk);
  end
  c i_static(x, clk);
endmodule
