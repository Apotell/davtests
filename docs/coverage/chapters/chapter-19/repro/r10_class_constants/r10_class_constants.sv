class G;
  static const int glim = 3;
endclass
class K;
  const int lim;
  bit [3:0] a;
  covergroup cg;
    coverpoint a { bins b = {[0:lim]}; }   // legal
  endgroup
  function new();
    lim = 5;                      // legal: before cg = new
    cg = new;
  endfunction
endclass
class L;
  const int lim;
  bit [3:0] a;
  covergroup cg;
    coverpoint a { bins b = {[0:lim]}; }
  endgroup
  function new();
    cg = new;
    lim = 5;                      // error: after the constructor call
  endfunction
endclass
class M;
  const int lim;
  bit [3:0] a;
  covergroup cg;
    coverpoint a { bins b = {[0:lim]}; }
  endgroup
  function new();
    for (int i = 0; i < 1; i++) begin
      lim = 5;                    // error: in a loop with the call
      cg = new;
    end
  endfunction
endclass
class N;
  bit [3:0] a;
  covergroup cg;
    coverpoint a { bins b = {[0:G::glim]}; }   // error: constant of another class
  endgroup
  function new();
    cg = new;
  endfunction
endclass
