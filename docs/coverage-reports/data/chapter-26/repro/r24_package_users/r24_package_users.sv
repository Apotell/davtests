package p;
  typedef logic [7:0] byte_t;
  int v = 3;
  function int f(int a);
    return a;
  endfunction
endpackage
package q;
  import p::*;
  byte_t w = byte_t'(v);
endpackage
interface ifc;
  p::byte_t d;
  int a = p::f(1);
endinterface
program prg;
  p::byte_t d;
  int a = p::f(2);
endprogram
checker chk (logic clk);
  int a = p::v;
endchecker
module top;
  import p::*;
  byte_t d;
  int a = f(v);
endmodule
