class c;
  rand randc int rr;                             // 2: error, rand and randc together
  rand real r;
  rand int a, b;
  randc bit [3:0] k;
  rand byte s;
  int st;
  constraint c1 { r dist { [1.0:2.0] := 1 }; }   // 8: error, real range with :=
  constraint c2 { r dist { [1.0:2.0] }; }        // 9: error, real range without weight
  constraint c3 { unique {a, k}; }               // 10: error, randc in a unique group
  constraint c4 { unique {a, s}; }               // 11: error, int and byte not equivalent
  constraint c5 { solve a before b; solve b before a; }  // 12: error, circular ordering
  constraint c6 { solve st before a; }           // 13: error, st is not rand
  constraint c7 { r dist { [1.0:2.0] :/ 1 }; }   // 14: legal (control)
  constraint c8 { unique {a, b}; }               // 15: legal (control)
endclass
