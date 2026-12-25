module top(input a, input b);
  wire n;
  assign n = a;
  assign n = b;
  wand wa;
  assign wa = a;
  assign wa = b;
  wire [1:0] m;
  assign m[0] = a;
  assign m[1] = b;
endmodule
// lines 2-4: legal, a wire with two continuous assignments (10.3.2: nets can be driven by multiple continuous assignments)
// lines 5-7: legal, a wand with two continuous assignments
// lines 8-10: control, legal: one continuous assignment to each bit of m
