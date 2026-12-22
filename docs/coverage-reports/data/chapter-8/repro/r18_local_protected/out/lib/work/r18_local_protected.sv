class C;
  local protected int a;
  local local int b;
  protected int c;
endclass
// line 2: illegal, a member both local and protected (8.18)
// line 3: illegal, a duplicated modifier (8.18)
// line 4: control, legal
