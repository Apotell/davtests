module top(input a);
  wire vectored w1;
  wire vectored [3:0] w2;
  wire (small) w3;
  trireg (small) t1;
  interconnect ic = a;
endmodule
// line 2: illegal, vectored without a packed dimension (10.3)
// line 3: control, legal: vectored with a packed dimension
// line 4: illegal, a charge strength on a wire (10.3, footnote to Syntax 10-1)
// line 5: control, legal: a charge strength on a trireg
// line 6: illegal, an interconnect net with a net declaration assignment (10.3.1)
