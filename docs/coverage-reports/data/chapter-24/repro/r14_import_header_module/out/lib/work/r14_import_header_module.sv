package pkg;
  int pv;
endpackage
module ok1 import pkg::*; (input int a);
endmodule
module ok2 import pkg::*; #(int W = 1) ();
endmodule
module bad import pkg::*;
  initial ;
endmodule
