class A;
  function new(int v); endfunction
endclass
class B extends A(5);
  function new();
    super.new(6);
  endfunction
endclass
class D extends A(7);
  function new();
  endfunction
endclass
// line 6: illegal, the extends specifier passes arguments, so the constructor shall not call super.new (8.17)
// line 9-11: control, legal
