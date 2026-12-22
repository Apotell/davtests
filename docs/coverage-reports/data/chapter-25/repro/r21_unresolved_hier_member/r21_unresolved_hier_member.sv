interface ebus_i;
  integer I;
endinterface
module sub;
  integer k;
endmodule
module Top;
  ebus_i ebus();
  sub s1();
  initial begin
    Top.ebus.I = 0;              // 11 control: a member of the interface
    Top.ebus.J = 0;              // 12 illegal: the interface declares no J
    Top.s1.k = 0;                // 13 control: a member of the module
    Top.s1.zz = 0;               // 14 illegal: the module declares no zz (control: reported?)
  end
endmodule
