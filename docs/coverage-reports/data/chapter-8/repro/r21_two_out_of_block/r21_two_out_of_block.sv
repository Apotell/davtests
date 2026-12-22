class C;
  extern function void f();
  extern function void g(int a = 1);
  extern function void h(int a = 1);
endclass
function void C::f(); endfunction
function void C::f(); endfunction
function void C::g(int a = 2); endfunction
function void C::h(int a = 1); endfunction
// line 7: illegal, a second out-of-block declaration of f (8.24)
// line 8: illegal, the default value differs from the prototype's (8.24)
// line 9: control, legal: identical default
