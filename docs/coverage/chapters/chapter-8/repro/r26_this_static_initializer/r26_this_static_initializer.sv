class C;
  int x;
  static int s = this.x;
  function int m(); return this.x; endfunction
endclass
// line 3: illegal, this outside non-static methods, constraints, inline constraints and covergroups (8.11)
// line 4: control, legal: this in a non-static method
