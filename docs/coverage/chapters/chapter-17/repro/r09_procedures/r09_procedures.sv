checker c_proc(logic a, logic clk);
  bit v, w, x, y;
  always @(posedge clk) v <= a;
  initial #5;
  always_comb begin
    #1 w = a;
  end
  always_ff @(posedge clk) begin
    x <= a;
  end
  always_latch if (a) y <= a;
  final $display("done");
endchecker
module top(input logic clk);
  logic a;
  c_proc i1(a, clk);
endmodule
