module top(input logic clk);
  bit [3:0] v;
  covergroup cg @(posedge clk);
    coverpoint v {
      ignore_bins i1 = {7, 8};            // legal
      ignore_bins i2 = (1 => 2 => 3);     // legal
      illegal_bins l1 = {9, 10};          // legal
      illegal_bins l2 = (4 => 5);         // legal
      ignore_bins i3 = (3 [=2]);          // error: unbounded length
      illegal_bins l3 = (3 [-> 2]);       // error: unbounded length
      ignore_bins i4 = default;           // error: default bin ignored
    }
  endgroup
  cg c = new;
endmodule
