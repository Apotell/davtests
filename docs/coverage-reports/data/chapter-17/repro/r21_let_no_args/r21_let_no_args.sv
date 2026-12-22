module top(input logic clk);
  logic a, b;
  let both = a && b;
  let both2() = a && b;
  initial d1: assert #0 (both);
  initial d2: assert #0 (both2());
endmodule
