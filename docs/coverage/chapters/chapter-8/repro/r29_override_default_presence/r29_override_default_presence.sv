class B;
  virtual function void f(int a = 1); endfunction
  virtual function void g(int a); endfunction
endclass
class D extends B;
  virtual function void f(int a); endfunction
  virtual function void g(int a = 2); endfunction
endclass
class D2 extends B;
  virtual function void f(int a = 5); endfunction
  virtual function void g(int a); endfunction
endclass
// lines 6-7: illegal, the presence of a default does not match the base method (8.20)
// lines 10-11: control, legal: defaults present where the base has one, with a different value
