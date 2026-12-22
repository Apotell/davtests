module top;
  typedef struct { int a; } S;
  typedef union tagged { void Invalid; int Valid; S Rec; } VInt;
  VInt vi;
  S sv;
  initial begin
    vi = tagged Bogus 5;
    vi = tagged Rec 5;
    vi = tagged Valid 5;
    vi = tagged Rec sv;
    vi = tagged Invalid;
  end
endmodule
// line 7: illegal, Bogus is not a member of VInt (11.9)
// line 8: illegal, 5 is not of the member type S (11.9)
// lines 9-11: control, legal
