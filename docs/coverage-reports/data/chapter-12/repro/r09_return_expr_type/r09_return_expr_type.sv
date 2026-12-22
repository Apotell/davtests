module top;
  function int f1(); return; endfunction
  function void f2(); return 5; endfunction
  task t1(); return 1; endtask
  function int f3(); return 7; endfunction
  typedef struct { int a; } s_t;
  function int f4(); s_t s; return s; endfunction
  int x;
  s_t s2;
  initial x = s2;
endmodule
