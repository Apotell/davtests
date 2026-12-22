package p;
  sequence s1(a);
    a;
  endsequence
  property pr1(a);
    a;
  endproperty
endpackage
module top;
  logic clk, b;
  assert property (@(posedge clk) p::pr1(b));   // 11 legal: fully resolved name
  assert property (@(posedge clk) p::s1(b));    // 12 legal: fully resolved name
endmodule
