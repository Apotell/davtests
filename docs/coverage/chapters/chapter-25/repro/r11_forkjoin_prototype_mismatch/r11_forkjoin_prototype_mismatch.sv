interface simple_bus;
  extern forkjoin task Read(input logic [7:0] raddr);
  modport target (export Read);
endinterface
module badMod (simple_bus.target a);
  task a.Read(input string raddr);       // 6 illegal: argument type differs from the prototype
  endtask
endmodule
module goodMod (simple_bus.target a);
  task a.Read(input logic [7:0] raddr);  // 10 control: same type
  endtask
endmodule
module top;
  simple_bus sb();
  badMod b1(sb);
  goodMod g1(sb);
endmodule
