// Predicates of several terms joined by &&& (IEEE 1800-2023 Sec 11.4.11, 12.6.2, 12.6.3), and a tagged
// union expression whose value is named as its member is (Sec 11.9).
module top;
  typedef union tagged {
    void Invalid;
    int Valid;
  } vint;

  vint v;
  int Valid;
  int x;
  logic a, b;

  initial begin
    x = v matches tagged Valid .n &&& a ? 1 : 2;
    if (v matches tagged Valid .n &&& (n > 0) &&& b) x = 3;
    if (a &&& b) x = 4;
    v = tagged Valid Valid;
  end
endmodule
