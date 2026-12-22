class A;
  static function new(); endfunction
endclass
class B;
  virtual function new(); endfunction
endclass
class D;
  local function new(); endfunction
endclass
// line 2: illegal, a static constructor (8.7)
// line 5: illegal, a virtual constructor (8.7)
// line 8: control, legal: a local constructor (8.7)
