package p1;
  int x, y;
endpackage
package p6;
  import p1::*;
  export p1::x;          // 6 counts as a reference to x
  int x;                 // 7 illegal
endpackage
package p9;
  import p1::*;
  int y;                 // 11 legal: no reference to y first
endpackage
