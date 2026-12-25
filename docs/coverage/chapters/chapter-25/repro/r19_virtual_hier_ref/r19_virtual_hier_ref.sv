interface h_if;
  logic a;
  assign a = top.ext;            // 3 hierarchical reference to an object outside the interface
endinterface
interface ok_if;
  logic a;
endinterface
module top;
  logic ext;
  virtual ok_if v1;              // 10 control
  virtual h_if v4;               // 11 illegal: h_if holds a hierarchical reference
endmodule
