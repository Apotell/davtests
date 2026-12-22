module top;
  logic clk, a, b, c, d, e;
  int data;
  sequence s1; int x; a ##1 (b[*0:1], x = data) ##1 c; endsequence
  sequence s2; int x; a ##1 (b == x); endsequence
  sequence s3(lv); int lv; (a, lv = data) ##1 b; endsequence
  sequence s4; int x; (a ##1 (b, x = data) ##1 c) or (d ##1 (e == x)); endsequence
  sequence s5; int x; (a, x += 1) ##1 b; endsequence
  sequence s6; chandle h; a ##1 b; endsequence
  sequence s_ok; int x; (a, x = data) ##1 (b == x); endsequence
endmodule
