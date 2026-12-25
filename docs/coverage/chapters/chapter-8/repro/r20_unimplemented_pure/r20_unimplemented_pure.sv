virtual class A;
  pure virtual function void p();
endclass
class B extends A;
endclass
virtual class V extends A;
endclass
class D extends A;
  virtual function void p(); endfunction
endclass
// line 4: illegal, the non-abstract B does not implement the pure virtual p (8.21)
// line 6: control, legal: an abstract subclass
// line 8-9: control, legal
