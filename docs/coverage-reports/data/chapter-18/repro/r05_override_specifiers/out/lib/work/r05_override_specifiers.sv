class base;
  rand int a;
  constraint ci { a > 0; }
  constraint :final cf { a < 100; }
endclass
class d1 extends base;
  constraint :initial ci { a > 1; }      // 7: error, initial on an override
  constraint :extends cn { a > 2; }      // 8: error, extends with nothing to override
  constraint cf { a < 50; }              // 9: error, overrides a final constraint
endclass
class d2 extends base;
  constraint :extends ci { a > 3; }      // 12: legal override (control)
  static constraint :initial cs { a < 7; } // 13: error, override specifier on a static constraint
  extern constraint :extends cp;         // 14: prototype with extends ...
endclass
constraint d2::cp { a != 5; }            // 16: error, block lacks the prototype's specifier
