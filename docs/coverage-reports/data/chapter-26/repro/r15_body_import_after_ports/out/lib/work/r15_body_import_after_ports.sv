package p;
  typedef logic [7:0] byte_t;
endpackage
module m1 (input byte_t d);   // 4 byte_t is not visible yet
  import p::*;
endmodule
module m2 import p::*; (input byte_t d);   // 7 legal: header import
endmodule
