package p1;
  int x, y;
endpackage
package p3;
  import p1::*;
  export p1::*;
  int q = x;             // 7 references x only
endpackage
package p8;
  import p1::*;
  export *::*;
endpackage
module m;
  import p3::*;
  int a = x;             // 15 legal: x was referenced in p3
  int b = y;             // 16 illegal: y was never imported into p3
endmodule
module n;
  import p8::*;
  int c = x;             // 20 illegal: p8 references nothing
endmodule
