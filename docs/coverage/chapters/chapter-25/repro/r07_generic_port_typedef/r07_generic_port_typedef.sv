interface ebus_i;
  typedef enum {Y, N} choice;
  choice Q;
  localparam True = 1;
  modport mp (input Q);
endinterface
module sub_g (interface.mp i);
  typedef i.choice yes_no;       // 8 legal, through the generic port
  int t;
  initial t = i.True;            // 10 legal
endmodule
module sub_n (ebus_i.mp i);
  typedef i.choice yes_no;       // 13 control: the named port
  int t;
  initial t = i.True;            // 15 control
endmodule
module Top;
  ebus_i ebus();
  sub_g s1(ebus.mp);
  sub_n s2(ebus.mp);
endmodule
