module top(input logic clk, input logic a, b);
  logic [7:0] v;
  clocking cb @(posedge clk);
    input  i1 = {a, b};
    input  i2 = a & b;
    output o1 = v[3:0];
    output o2 = a & b;
    output o3 = 1'b1;
  endclocking
endmodule
