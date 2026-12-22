module top;
  typedef struct { int a; } S1;
  typedef struct { int a; } S2;
  S1 s1, r1;
  S2 s2;
  logic c;
  initial begin
    r1 = c ? s1 : s2;
    r1 = c ? s1 : r1;
  end
endmodule
// line 8: illegal, the two expressions are unpacked structs of different types (11.4.11)
// line 9: control, legal: both expressions of type S1
