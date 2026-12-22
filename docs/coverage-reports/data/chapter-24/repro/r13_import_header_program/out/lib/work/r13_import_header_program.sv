package pkg;
  int pv;
endpackage
program ok1 import pkg::*; (input int a);
endprogram
program ok2 import pkg::*; #(int W = 1) ();
endprogram
program bad import pkg::*;
  initial ;
endprogram
