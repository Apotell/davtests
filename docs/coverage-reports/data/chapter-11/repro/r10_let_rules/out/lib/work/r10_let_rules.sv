module top;
  logic a, b, c;
  initial c = f1(a, b);
  let f1(x, y) = x & y;
  sub u();
  initial c = u.g(a);
  initial c = f1(a, b);
endmodule
module sub;
  let g(x) = x;
endmodule
// line 3: illegal, f1 is used before its let declaration (11.12)
// line 6: illegal, a hierarchical reference to a let (11.12)
// line 7: control, legal
