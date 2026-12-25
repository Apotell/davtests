class c;
  rand int a, b, d, e;
  function int f_out(input int x, output int y); y = x; return x; endfunction
  function int f_ref(ref int x); return x; endfunction
  function int f_cref(const ref int x); return x; endfunction
  function int f_in(int x); return x + 1; endfunction
  constraint c1 { a == f_out(b, d); }   // 7: error, function with an output argument
  constraint c2 { b == f_ref(e); }      // 8: error, function with a ref argument
  constraint c3 { d == f_cref(e); }     // 9: legal, const ref (control)
  constraint c4 { e == f_in(1); }       // 10: legal (control)
endclass
