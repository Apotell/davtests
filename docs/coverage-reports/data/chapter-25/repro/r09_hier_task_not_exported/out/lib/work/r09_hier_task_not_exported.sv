interface simple_bus;
  logic req;
  modport target (input req);
endinterface
module memMod (simple_bus.target a);
  task a.Read;                   // 6 illegal: not extern in the interface, not exported
  endtask
endmodule
interface good_bus;
  extern task Read;
  modport target (export Read);
endinterface
module goodMod (good_bus.target a);
  task a.Read;                   // 14 control: exported by the modport
  endtask
endmodule
module top;
  simple_bus sb();
  memMod mem(sb);
  good_bus gb();
  goodMod gm(gb);
endmodule
