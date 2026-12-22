package p1;
  int x;
endpackage
package p7;
  int x;
endpackage
package p2;
  import p1::x;
  export p1::x;          // 9 legal
  export p7::x;          // 10 illegal: not imported from p7
endpackage
