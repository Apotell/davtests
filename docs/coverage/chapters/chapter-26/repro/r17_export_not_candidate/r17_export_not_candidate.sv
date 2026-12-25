package p1;
  int x;
endpackage
package p2;
  import p1::*;
  export p1::x;          // 6 legal
  export p1::z;          // 7 illegal: p1 declares no z
endpackage
