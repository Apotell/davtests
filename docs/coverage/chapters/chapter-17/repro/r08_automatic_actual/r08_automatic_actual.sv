checker c_assign(logic a, logic clk);
  bit v;
  assign v = a;
endchecker
module top(input logic clk);
  logic x;
  always @(posedge clk) begin
    automatic logic t = x;
    c_assign i1(t, clk);
  end
  c_assign i2(x, clk);
endmodule
