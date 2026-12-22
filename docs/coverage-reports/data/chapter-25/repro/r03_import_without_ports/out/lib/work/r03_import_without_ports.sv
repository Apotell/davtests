package p;
  typedef int t;
endpackage
interface b_if import p::*; (input logic c);   // 4 legal: import followed by a port list
endinterface
interface a_if import p::*;                    // 6 illegal: no parameter port list, no port list
  t x;
endinterface
