interface simple_bus;
  extern forkjoin task Read(input logic [7:0] raddr);
  modport target (export Read);
endinterface
module memMod (simple_bus.target a);
  task a.Read(input logic [7:0] raddr);
  endtask
endmodule
module top;
  simple_bus sb_intf();
  memMod mem1(sb_intf);
  memMod mem2(sb_intf);
  initial disable sb_intf.Read;  // 13 legal (25.7.4): disables all calls of the task
endmodule
