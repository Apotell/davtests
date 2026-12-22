module top(input logic clk, input logic a);
  initial begin : blk
    automatic logic av;
  end
  clocking cb @(posedge clk);
    input a;
    input nosuch;
    input x = blk.av;
  endclocking
endmodule
