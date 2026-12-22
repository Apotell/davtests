interface simple_bus;
  function int inc(int x);
    return x + 1;
  endfunction
  task targetRead;
  endtask
endinterface
module g_mod (interface a);
  int r;
  initial a.targetRead;          // 10 legal, through the generic port
  assign r = a.inc(4);           // 11 legal
endmodule
module n_mod (simple_bus a);
  int r;
  initial a.targetRead;          // 15 control: the named port
  assign r = a.inc(4);           // 16 control
endmodule
module top;
  simple_bus sb();
  g_mod g(sb);
  n_mod n(sb);
endmodule
