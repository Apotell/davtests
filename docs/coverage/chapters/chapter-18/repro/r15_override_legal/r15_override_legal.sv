class base;
  rand int a;
  constraint ci { a > 0; }
  constraint :final cf { a < 100; }      // 4: legal, final constraint
endclass
class d2 extends base;
  constraint :extends ci { a > 3; }      // 7: legal override
  constraint :initial cn { a != 5; }     // 8: legal, new constraint
endclass
