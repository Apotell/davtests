class A;
  virtual function void v(); endfunction
  virtual function :final void fv(); endfunction
  function void n(); endfunction
endclass
class B extends A;
  virtual function :extends void n(); endfunction
  virtual function void fv(); endfunction
  virtual function :initial void v(); endfunction
  virtual function :extends void v2(); endfunction
endclass
class D extends A;
  virtual function :extends void v(); endfunction
endclass
// line 7: illegal, :extends on a method that overrides no virtual method (n is not virtual in A) (8.20)
// line 8: illegal, overrides fv, which A declares :final (8.20)
// line 9: illegal, :initial on a method that overrides the virtual A::v (8.20)
// line 10: illegal, :extends on a method that overrides nothing (8.20)
// line 13: control, legal: :extends on an override of the virtual A::v
