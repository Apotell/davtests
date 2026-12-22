interface ebus_i;
  integer I;
  logic Q;
  modport mp (input Q);
endinterface
module sub_g (interface.mp i);
  initial i.I = 0;               // 7 illegal: I is not listed in mp
endmodule
module sub_n (ebus_i.mp i);
  initial i.I = 0;               // 10 control: reported through the named port
endmodule
module Top;
  ebus_i ebus();
  sub_g s1(ebus.mp);
  sub_n s2(ebus.mp);
endmodule
