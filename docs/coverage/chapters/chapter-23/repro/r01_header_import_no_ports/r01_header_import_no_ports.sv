package p;
  int x;
endpackage
module ok1 import p::*; (input a);
endmodule
module ok2 import p::*; #(parameter int W = 1) ();
endmodule
module bad import p::*;
endmodule
