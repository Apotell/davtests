package p;
  const int c = 1;
endpackage
package q;
  const int c = 0;
endpackage
module m;
  import p::*;
  import q::*;
  int a = p::c;          // 10 legal: qualified
  int b = c;             // 11 illegal: both wildcard imports define c
endmodule
