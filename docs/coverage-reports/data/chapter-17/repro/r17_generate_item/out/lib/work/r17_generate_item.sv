checker c_gen(logic a, logic clk);
  bit v, w;
  always_ff @(posedge clk) v = a;
  if (1) begin : g
    always_ff @(posedge clk) w = a;
  end
endchecker
module top(input logic clk);
  logic a;
  c_gen i1(a, clk);
endmodule
