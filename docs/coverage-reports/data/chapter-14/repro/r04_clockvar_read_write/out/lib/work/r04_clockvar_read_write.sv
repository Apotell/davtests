module top(input logic clk);
  logic a, b, c, x;
  default clocking cb @(posedge clk);
    input a;
    output b;
    inout c;
  endclocking
  initial begin
    cb.a <= 1;
    x = cb.b;
    @(cb.b);
    cb.c <= 1;
    x = cb.c;
    x = cb.a;
    cb.b <= 1;
    @(cb);
    @(cb.a);
  end
endmodule
