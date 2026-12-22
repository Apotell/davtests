module top;
  typedef struct { int a; int b; int c; } s_t;
  s_t s1 = '{a: 1};
  s_t s2 = '{1, 2};
  s_t ok1 = '{a: 1, b: 2, c: 3};
  s_t ok2 = '{a: 1, default: 0};
  s_t ok3 = '{1, 2, 3};
endmodule
// line 3: illegal, members b and c are covered by no rule (10.9.2)
// line 4: illegal, 2 items for 3 members (10.9.2)
// lines 5-7: control, legal
