interface class I;
  pure virtual function void f(int a = $urandom);
  pure virtual function void g(int a = 1);
endclass
class C implements I;
  virtual function void f(int a = 0); endfunction
  virtual function void g(int a = 2); endfunction
endclass
class C2 implements I;
  virtual function void f(int a = 0); endfunction
  virtual function void g(int a = 1); endfunction
endclass
// line 2: illegal, the default of an interface class method is not a constant expression (8.26.8)
// line 7: illegal, the default differs from the interface class method's (8.26.8)
// line 11: control, legal
