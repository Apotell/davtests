package p;
  int x;
  int y;
endpackage
module top;
  import p::*;
  if (1) begin : b
    initial x = 1;       // 8 makes p::x locally visible in top
  end
  int x;                 // 10 illegal: declared after p::x became locally visible
  int z = y;             // 11 makes p::y locally visible in top
  int y;                 // 12 illegal: declared after p::y became locally visible
endmodule
