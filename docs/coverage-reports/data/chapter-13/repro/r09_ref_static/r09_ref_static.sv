module top;
  logic v;
  task t1(ref logic a); endtask
  function int f1(ref logic a); return 0; endfunction
  task automatic t2(ref logic a); endtask
endmodule
