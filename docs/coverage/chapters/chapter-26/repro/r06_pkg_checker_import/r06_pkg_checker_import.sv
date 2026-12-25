package p;
  checker ck(logic a);
  endchecker
endpackage
module top;
  import p::*;
  logic b;
  ck c1(b);              // 8 legal: wildcard-imported checker
endmodule
