module top(input logic clk, input logic a);
  initial begin : blk
    static logic sv;
  end
  clocking cb @(posedge clk);
    input h1 = top.a;
    input h2 = blk.sv;
  endclocking
  initial $display(blk.sv);
endmodule
