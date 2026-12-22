class A;
  function new(int v); endfunction
endclass
class B extends A;
  int x;
  function new();
    x = 1;
    super.new(2);
  endfunction
endclass
class D extends A;
  function new();
    super.new(3);
  endfunction
endclass
// line 8: illegal, super.new is not the first statement of the constructor (8.15, 8.17)
// line 13: control, legal
