module top;
  function void f1(int a); return a; endfunction
  task t1; return 1; endtask
  function int f2(); return; endfunction
  int x;
  initial x = f1(2);
  initial $display("%d", f1(3));
endmodule
