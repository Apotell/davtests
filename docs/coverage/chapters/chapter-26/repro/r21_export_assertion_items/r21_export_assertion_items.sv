package p1;
  property pr(a);
    a;
  endproperty
  sequence sq(a);
    a;
  endsequence
  let le(a) = a + 1;
endpackage
package p2;
  import p1::*;
  export p1::*;
endpackage
module m (input logic clk, input logic a);
  import p2::*;
  assert property (@(posedge clk) pr(a));   // 16 illegal: pr was never imported into p2
  assert property (@(posedge clk) sq(a));   // 17 illegal: sq was never imported into p2
  int b = le(1);                            // 18 illegal: le was never imported into p2
endmodule
