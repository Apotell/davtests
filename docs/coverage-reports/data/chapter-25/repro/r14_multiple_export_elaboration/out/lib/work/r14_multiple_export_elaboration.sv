interface simple_bus;
  extern task Ping(input int v);
  extern function int Get();
  modport target (export Ping, Get);
endinterface
module pingMod (simple_bus.target a);
  task a.Ping(input int v);
  endtask
  function int a.Get();
    return 1;
  endfunction
endmodule
module top;
  simple_bus sb();
  pingMod p1(sb);                // 15 first exporter
  pingMod p2(sb);                // 16 second exporter of Ping (task without forkjoin) and of Get (function)
endmodule
