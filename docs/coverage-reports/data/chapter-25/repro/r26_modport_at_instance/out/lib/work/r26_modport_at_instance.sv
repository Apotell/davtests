interface simple_bus;
  modport target (import targetRead);
  task targetRead;
  endtask
  task initiatorRead;
  endtask
endinterface
module memMod (simple_bus a);
  initial a.initiatorRead;       // 9 not imported by the modport that the instance selects
endmodule
module top;
  simple_bus sb_intf();
  memMod mem(sb_intf.target);    // 13 selects the modport target
endmodule
