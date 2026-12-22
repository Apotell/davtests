module top(input a, input b);
  logic v1;
  assign v1 = a;
  initial v1 = 0;
  logic v2 = 0;
  assign v2 = a;
  logic v3;
  assign v3 = a;
  assign v3 = b;
  assign v4 = a;
  logic v4;
  logic ok;
  assign ok = a;
  wire n;
  assign n = a;
  assign n = b;
endmodule
// line 4: illegal, a procedural assignment to v1, which a continuous assignment drives (10.3.2)
// lines 5-6: illegal, v2 has an initializer and a continuous assignment (10.3.2)
// lines 8-9: illegal, two continuous assignments drive the variable v3 (10.3.2)
// lines 10-11: illegal, v4 is assigned before it is declared (10.3.2)
// lines 12-13: control, legal: one continuous assignment to a variable
// lines 14-16: control, legal: a net with two continuous assignments
