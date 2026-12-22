class A;
  int count;
endclass
class B extends A;
endclass
class C extends B;
  function int f(); return super.super.count; endfunction
  function int g(); return super.count; endfunction
endclass
// line 7: illegal, super.super is not allowed (8.15)
// line 8: control, legal
