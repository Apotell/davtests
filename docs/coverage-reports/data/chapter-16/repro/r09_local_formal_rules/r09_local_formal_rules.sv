module top;
  logic clk, x, y;
  sequence s_bad (
    local inout logic b, c = 1'b0,
    local d = y
  );
    x;
  endsequence
  sequence s_ok (local input logic p = y);
    x ##1 (x == p);
  endsequence
endmodule
