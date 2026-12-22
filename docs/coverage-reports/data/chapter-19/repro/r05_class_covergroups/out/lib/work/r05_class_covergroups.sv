class C;
  bit [3:0] a;
  covergroup cg;
    coverpoint a;
  endgroup
  covergroup cg2;
    coverpoint a;
  endgroup
  function new();
    cg = new;                     // legal
    cg2 = new;                    // legal: second covergroup
  endfunction
  function void reset();
    cg = new;                     // error: assigned outside new()
  endfunction
endclass
class B;
  local bit [3:0] secret;
  protected bit [3:0] prot;
  covergroup g;
    coverpoint secret;            // legal: covers a local property
    coverpoint prot;
  endgroup
  function new();
    g = new;
  endfunction
endclass
class D extends B;
  covergroup extends g;
    coverpoint secret;            // error: new model for a local base property
  endgroup
  function new();
    super.new();
  endfunction
endclass
class E;
  int m_x;
  event m_z;
  covergroup cov1(int w) @m_z;
    option.weight = w;            // legal: option from an argument
    coverpoint m_x;
  endgroup
  function new(int p1);
    cov1 = new(p1);
  endfunction
endclass
module top;
  C c = new;
  E e = new(2);
  initial c.cg = null;            // error: assigned outside new()
endmodule
