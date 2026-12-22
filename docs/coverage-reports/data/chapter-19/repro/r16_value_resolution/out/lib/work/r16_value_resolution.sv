module top(input logic clk);
  bit [2:0] p1;
  bit signed [2:0] p2;
  covergroup g1 @(posedge clk);
    coverpoint p1 {
      bins b1 = { 1, [2:5], [6:10]};      // warning: [6:10]
      bins b2 = {-1, [1:10], 15};         // warning: -1, [1:10], 15
    }
    coverpoint p2 {
      bins b3 = { 1, [2:5], [6:10]};      // warning: [2:5], [6:10]
      bins b4 = {-1, [1:10], 15};         // warning: [1:10], 15
      bins b5 = { 1, 2, 3 };              // control: no warning
    }
  endgroup
  g1 g = new;
endmodule
