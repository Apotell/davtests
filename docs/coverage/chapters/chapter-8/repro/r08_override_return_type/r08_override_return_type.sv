virtual class V;
  pure virtual function bit g();
  virtual function void h(int a); endfunction
endclass
class W extends V;
  virtual function string g(); return ""; endfunction
  virtual function void h(int b); endfunction
endclass
// line 6: illegal, the override of g returns string; the prototype returns bit (8.20)
// line 7: control, illegal: the override of h renames its argument (8.20)
