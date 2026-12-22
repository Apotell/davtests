package q;
  const int c = 0;
endpackage
module m1;
  int c;                 // 5 local declaration
  import q::c;           // 6 illegal: explicit import of a name declared in the scope
endmodule
module m2;
  import q::c;           // 9 explicit import
  int c;                 // 10 illegal: declared after the explicit import
endmodule
module m3 import q::c; (input int a);
  int c;                 // 13 illegal: header import, then a declaration
endmodule
module m4;
  import q::*;
  int c;                 // 17 legal: a wildcard import does not conflict with a declaration
endmodule
