interface SBus;
  logic req;
endinterface
module top;
  SBus s();
  virtual SBus v = s;
  logic r, r2;
  initial r2 = v.req;            // 8 legal: procedural use
  assign r = v.req;              // 9 illegal: continuous assignment
endmodule
