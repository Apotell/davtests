class C;
endclass
module top;
  weak_reference #(int) wi;
  weak_reference #(C) wc;
endmodule
// line 4: illegal, the type parameter of weak_reference shall be a class type (8.30.1)
// line 5: control, legal: weak_reference of a class
