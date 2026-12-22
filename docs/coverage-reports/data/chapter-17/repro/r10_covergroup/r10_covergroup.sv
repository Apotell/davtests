checker c_cg(logic a, logic clk);
  covergroup cg @(posedge clk); coverpoint a; endgroup
  cg cg_ok = new();
  always_ff @(posedge clk) begin
    static cg cg_bad = new();
  end
endchecker
module top(input logic clk);
  logic x;
  c_cg i1(const'(x), clk);
  c_cg i2(x, clk);
endmodule
