module top(input logic clk);
  if (1) begin : g
    global clocking gc @(posedge clk); endclocking
  end
endmodule
interface ifc(input logic clk);
  global clocking ig @(posedge clk); endclocking
endinterface
program pr(input logic clk);
  global clocking pg1 @(posedge clk); endclocking
  global clocking pg2 @(negedge clk); endclocking
endprogram
module m2(input logic clk);
  global clocking @(posedge clk); endclocking
endmodule
interface ifc2(input logic clk);
  global clocking ig1 @(posedge clk); endclocking
  global clocking ig2 @(negedge clk); endclocking
endinterface
