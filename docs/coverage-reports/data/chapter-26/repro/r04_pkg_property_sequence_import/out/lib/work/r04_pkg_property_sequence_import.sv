package p;
  sequence s1(a);
    a;
  endsequence
  property pr1(a);
    a;
  endproperty
endpackage
module top;
  import p::*;
  logic clk, b;
  sequence s_l(a);
    a;
  endsequence
  property pr_l(a);
    a;
  endproperty
  assert property (@(posedge clk) pr_l(b));   // 18 control: declared in the module
  assert property (@(posedge clk) s_l(b));    // 19 control: declared in the module
  assert property (@(posedge clk) pr1(b));    // 20 legal: wildcard-imported property
  assert property (@(posedge clk) s1(b));     // 21 legal: wildcard-imported sequence
endmodule
