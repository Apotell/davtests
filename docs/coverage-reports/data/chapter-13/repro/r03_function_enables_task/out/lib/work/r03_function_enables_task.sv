module top;
  task t; endtask
  function void f(); t; endfunction
  function void g(); t(); endfunction
  task t2; t; endtask
  function void h(); fork t; join_none endfunction
  function void k(); int i; i = 0; t; endfunction
  function void m(); begin t; end endfunction
endmodule
