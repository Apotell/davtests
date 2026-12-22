module top(inout wire [3:0] p, inout wire [7:0] q, inout wire [7:0] r);
  alias p = q;
  alias q = r;
endmodule
// line 2: illegal, a 4-bit and an 8-bit net (10.11: each member shall be the same size)
// line 3: control, legal: two 8-bit wire nets
