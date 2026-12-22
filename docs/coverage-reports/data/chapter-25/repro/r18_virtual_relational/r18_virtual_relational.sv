interface SBus;
  logic req;
endinterface
module top;
  virtual SBus v1, v2;
  bit b;
  initial begin
    b = (v1 == v2);              // 8 legal
    b = (v1 != v2);              // 9 legal
    b = (v1 < v2);               // 10 illegal: only =, == and != are allowed
  end
endmodule
