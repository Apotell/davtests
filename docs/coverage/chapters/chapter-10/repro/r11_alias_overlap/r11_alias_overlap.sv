module overlap(inout wire [15:0] bus16, inout wire [11:0] low12, high12);
  alias bus16 = {high12[11:8], low12};
  alias bus16 = {high12, low12[3:0]};
endmodule
module self_alias(inout wire [15:0] bus16, inout wire [11:0] low12, high12);
  alias bus16 = {high12, bus16[3:0]} = {bus16[15:12], low12};
endmodule
module ok(inout wire [15:0] bus16, inout wire [11:0] low12, high12);
  alias bus16[11:0] = low12;
  alias bus16[15:4] = high12;
endmodule
// lines 2-3: illegal, the top 4 and bottom 4 bits are aliased twice (10.11 example)
// line 6: illegal, bits of bus16 aliased to themselves (10.11 example)
// lines 9-10: control, legal (10.11 example)
