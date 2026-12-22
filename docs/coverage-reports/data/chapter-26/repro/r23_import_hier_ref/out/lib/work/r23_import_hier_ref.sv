package p;
  int x;
endpackage
module child;
  import p::*;
  int y = x;
endmodule
module top;
  child c();
  int z = c.x;           // 10 illegal: an imported name is not visible by hierarchical reference
endmodule
