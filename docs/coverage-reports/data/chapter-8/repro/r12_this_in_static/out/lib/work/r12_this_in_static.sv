class C;
  int x;
  static int s;
  static function int f(); return this.x; endfunction
  static function int g(); return x; endfunction
  virtual static function void v(); endfunction
  function int h(); return this.x + s; endfunction
endclass
// line 4: illegal, this in a static method (8.10)
// line 5: illegal, a static method uses a non-static property (8.10)
// line 6: illegal, a static method declared virtual (8.10)
// line 7: control, legal: this and a static property in a non-static method
