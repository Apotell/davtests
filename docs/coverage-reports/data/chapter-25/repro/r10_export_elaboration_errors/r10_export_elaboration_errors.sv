interface bus1;
  modport target (export Read);
endinterface
module mod1 (bus1.target a);     // 4 does not define Read (25.7: elaboration error)
endmodule
interface bus2;
  modport target (export task Read(input logic [7:0] raddr));
endinterface
module mod2 (bus2.target a);
  task a.Read(input int raddr);  // 10 does not match the export prototype (25.7: elaboration error)
  endtask
endmodule
module top;
  bus1 b1();
  mod1 m1(b1);
  bus2 b2();
  mod2 m2(b2);
endmodule
