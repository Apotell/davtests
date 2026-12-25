class base;
  bit [3:0] a;
  covergroup g1;
    coverpoint a;
  endgroup
  function new();
    g1 = new;
  endfunction
endclass
class derived extends base;
  bit d;
  covergroup extends g1;          // legal: g1 is declared in base
    coverpoint d;
  endgroup
  function new();
    super.new();
  endfunction
endclass
class other;
  bit e;
  covergroup extends g2;          // error: no base class
    coverpoint e;
  endgroup
endclass
class derived2 extends base;
  bit f;
  covergroup extends g3;          // error: base declares no g3
    coverpoint f;
  endgroup
endclass
module top;
  logic [3:0] a;
  covergroup cg;
    coverpoint a;
  endgroup
  covergroup extends cg;          // error: extends outside a class
    coverpoint a;
  endgroup
endmodule
