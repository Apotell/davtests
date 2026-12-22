interface class I;
  pure virtual function void f();
  pure virtual function void g();
endclass
class C implements I;
  virtual function void f(); endfunction
endclass
virtual class V implements I;
  virtual function void f(); endfunction
endclass
virtual class W implements I;
  virtual function void f(); endfunction
  pure virtual function void g();
endclass
// line 5: illegal, C does not implement g (8.26)
// line 8: illegal, the virtual class V neither implements nor redeclares g (8.26, 8.26.7)
// line 11-14: control, legal: g redeclared pure virtual (8.26.7)
