virtual class base;
  rand int a;
  pure constraint pc;              // 3: legal in an abstract class (control)
endclass
class leaf extends base;           // 5: error, non-abstract class does not implement pc
endclass
class plain;
  rand int b;
  pure constraint pc2;             // 9: error, pure constraint in a non-abstract class
endclass
virtual class base2;
  rand int d;
  pure constraint pc3;             // 13: pure constraint ...
  constraint pc3 { d > 0; }        // 14: error, constraint block of the same name
endclass
class good extends base;           // 16: legal, implements pc (control)
  constraint pc { a > 0; }
endclass
