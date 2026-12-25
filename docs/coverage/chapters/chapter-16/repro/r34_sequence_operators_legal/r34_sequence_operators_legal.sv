module top;
  logic clk, clk2, a, b, c;
  int x;
  sequence s; a ##1 b; endsequence
  s01: assert property (@(posedge clk) first_match(a ##[1:3] b));
  s02: assert property (@(posedge clk) (a ##1 b) within (c ##[1:5] c));
  s03: assert property (@(posedge clk) a throughout (b ##1 c));
  s04: assert property (@(posedge clk) (a ##1 b) intersect (c ##1 c));
  s05: assert property (@(posedge clk) a ##[*] b);
  s06: assert property (@(posedge clk) a ##[+] b);
  s07: assert property (@(posedge clk) a[*] ##1 b);
  s08: assert property (@(posedge clk) a[+] ##1 b);
  s09: assert property (@(posedge clk) a[=2] ##1 b);
  s10: assert property (@(posedge clk) a[->2] ##1 b);
  s11: assert property (@(posedge clk) a ##[1:$] b);
  s12: assert property (@(posedge clk) s.triggered |=> c);
  s13: assert property (@(posedge clk2) s.matched |=> c);
  s14: assert property (@(posedge clk) (a, x = 1) ##1 (b, x++) ##1 (c == x));
endmodule
