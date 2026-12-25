class c;
  rand int a, b, d, e, f;
  extern constraint c1;            // 3: error, explicit prototype without external block
  extern constraint c2;            // 4: prototype with two external blocks
  constraint c3;                   // 5: implicit prototype, no block: empty, warning allowed
  extern constraint c4;            // 6: prototype ...
  constraint c4 { d > 0; }         // 7: error, constraint block of the same name
  static constraint c5;            // 8: static prototype ...
  extern constraint c6;            // 9: legal pair (control)
endclass
constraint c::c2 { a > 0; }        // 11: external block for c2
constraint c::c2 { a < 9; }        // 12: error, second external block for c2
constraint c::c5 { e > 0; }        // 13: error, block not static but prototype is
constraint c::c6 { f > 0; }        // 14: legal (control)
