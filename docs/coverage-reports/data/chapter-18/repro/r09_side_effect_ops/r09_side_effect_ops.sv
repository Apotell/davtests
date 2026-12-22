class c;
  rand int a, b;
  int n;
  constraint c1 { a == n++; }       // 4: error, ++ not allowed
  constraint c2 { b == --n; }       // 5: error, -- not allowed
  constraint c3 { b == n + 1; }     // 6: legal (control)
endclass
