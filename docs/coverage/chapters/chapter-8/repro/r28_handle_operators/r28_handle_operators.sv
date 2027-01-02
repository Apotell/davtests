class C; endclass
class E; endclass
module top;
  C c1, c2;
  E e1;
  int n;
  initial begin
    c1++;
    n = c1 + 1;
    if (c1 < c2) n = 1;
    if (c1 == e1) n = 2;
    if (c1 == c2) n = 3;
  end
endmodule
// lines 8-10: illegal, only equality, case equality, ?: and assignment apply to class handles (8.4)
// line 11: illegal, neither handle is assignment compatible with the other (8.4)
// line 12: control, legal
