package p;
  int x;
endpackage
module top;
  import p::*;
  if (1) begin : b
    initial x = 1;       // 7 binds to p::x: the block's x is declared later
    int x;               // 8
    initial x = 2;       // 9 binds to the block's x
  end
endmodule
