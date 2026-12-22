module top;
  logic s;
  real r;
  logic [7:0] v;
  int i;
  logic t;
  logic [3:0] p;
  initial begin
    t = s[0];
    t = r[0];
    p = v[i:0];
    p = v[0:3];
    p = v[i+:0];
    p = v[i+:i];
    p = v[i+:4];
    p = v[7:4];
  end
endmodule
// line 9: illegal, a bit-select of a scalar (11.5.1)
// line 10: illegal, a bit-select of a real variable (11.5.1)
// line 11: illegal, a non-constant msb_expr (11.5.1)
// line 12: illegal, the first expression addresses a less significant bit than the second (11.5.1)
// line 13: illegal, width_expr 0 is not positive (11.5.1)
// line 14: illegal, width_expr is not constant (11.5.1)
// lines 15-16: control, legal
