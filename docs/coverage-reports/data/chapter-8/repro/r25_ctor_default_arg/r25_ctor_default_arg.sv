class A;
  function new(int a, int b = 2); endfunction
endclass
class B extends A;
  function new(default, int c = 3);
    super.new(default);
  endfunction
endclass
class D extends A(default);
endclass
class E;
  function new(default); endfunction
endclass
// line 5-6: legal, default expands to the arguments of A::new and is passed on (8.17)
// line 9: legal, default as the sole argument of the extends specifier (8.17)
// line 12: illegal, default in a class that extends nothing (8.17)
