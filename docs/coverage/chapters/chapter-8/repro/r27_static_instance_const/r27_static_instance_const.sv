class C;
  static const int k;
  static const int g = 5;
  const int i;
  function new(); i = 1; endfunction
endclass
// line 2: illegal, an instance constant (no initial value) declared static (8.19)
// lines 3-5: control, legal: a static global constant, and an instance constant assigned in new
