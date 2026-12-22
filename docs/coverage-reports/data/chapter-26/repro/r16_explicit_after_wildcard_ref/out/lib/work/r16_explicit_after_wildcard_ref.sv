package p;
  const int c = 1;
endpackage
package q;
  const int c = 0;
endpackage
module m1;
  import q::*;
  wire a = c;            // 9 imports q::c
  import p::c;           // 10 illegal: conflicts with q::c
endmodule
module m2;
  import q::*;
  import p::c;           // 14 legal: no reference came first
  wire a = c;
endmodule
