class C;
  typedef int T;
  extern function T f();
  extern function T g();
endclass
function C::T C::f(); return 0; endfunction
function T C::g(); return 0; endfunction
// line 6: control, legal: the return type written with the class scope (8.24)
// line 7: illegal, T is outside the class scope, so it is not defined there (8.24)
