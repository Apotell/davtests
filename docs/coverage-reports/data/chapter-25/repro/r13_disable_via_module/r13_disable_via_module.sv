interface simple_bus;
  extern forkjoin task Read(input logic [7:0] raddr);
  modport target (export Read);
endinterface
module memMod (simple_bus.target a);
  task a.Read(input logic [7:0] raddr);
  endtask
  task plain;
  endtask
endmodule
module top;
  simple_bus sb_intf();
  memMod mem1(sb_intf);
  memMod mem2(sb_intf);
  initial disable mem1.plain;    // 15 control: a task declared by name in the module
  initial disable mem1.a.Read;   // 16 legal (25.7.4): only that instance's task call
endmodule
