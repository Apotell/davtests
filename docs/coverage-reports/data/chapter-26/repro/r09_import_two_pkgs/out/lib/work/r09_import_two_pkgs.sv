package p;
  const int c = 1;
endpackage
package q;
  const int c = 0;
endpackage
module m1;
  import p::c;           // 8 explicit import
  import q::c;           // 9 illegal: the same identifier from another package
endmodule
module m2;
  import p::c;           // 12 legal: the same identifier from the same package twice
  import p::c;
endmodule
