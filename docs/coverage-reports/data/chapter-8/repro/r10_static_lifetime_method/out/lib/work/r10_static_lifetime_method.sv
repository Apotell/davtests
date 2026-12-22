class C;
  function static int f(); return 1; endfunction
  static function int g(); return 2; endfunction
endclass
// line 2: illegal, a class method with a static lifetime (8.6)
// line 3: control, legal: a static method
