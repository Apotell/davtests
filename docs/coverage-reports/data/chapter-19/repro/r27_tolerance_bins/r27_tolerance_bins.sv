module top(input logic clk);
  real r;
  bit [7:0] v;
  covergroup cg @(posedge clk);
    rp : coverpoint r {
      bins a2[] = { [1.0:3.0], 7.5, [8.5+/-0.1] };   // legal
      bins a3 = { [9.0+%-5.0] };                     // legal
    }
    vp : coverpoint v {
      bins t = { [100+/-5] };                        // legal
    }
  endgroup
  cg c = new;
endmodule
