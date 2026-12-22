module top;
  logic clk, en, b;
  logic a, c, d;
  logic [1:0] e;
  always_comb a = b;
  initial a = 1;
  always_latch if (en) c <= b;
  always @(b) c = b;
  always_ff @(posedge clk) d <= b;
  initial d = 0;
  always_comb e[0] = b;
  always_comb e[1] = b;
endmodule
// line 6: illegal, a is assigned by always_comb (line 5) and by another process (9.2.2.2)
// line 8: illegal, c is assigned by always_latch (line 7) and by another process (9.2.2.3)
// line 10: illegal, d is assigned by always_ff (line 9) and by another process (9.2.2.4)
// lines 11-12: control, legal: independent elements of e assigned by two always_comb procedures (9.2.2.2)
