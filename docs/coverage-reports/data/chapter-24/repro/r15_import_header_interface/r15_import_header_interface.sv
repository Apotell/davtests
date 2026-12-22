package pkg;
  int pv;
endpackage
interface ok1 import pkg::*; (input int a);
endinterface
interface ok2 import pkg::*; #(int W = 1) ();
endinterface
interface bad import pkg::*;
  logic s;
endinterface
