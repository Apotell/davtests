package p;
  checker ck(logic a);
  endchecker
endpackage
module top;
  logic b;
  p::ck c1(b);           // 7 legal: ps_checker_identifier with a package scope
endmodule
