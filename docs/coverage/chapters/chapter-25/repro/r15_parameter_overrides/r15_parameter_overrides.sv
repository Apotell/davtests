interface lp_if #(parameter int N = 4);
  localparam W = 8;
endinterface
module mm #(parameter int N = 4);
  localparam W = 8;
endmodule
module top;
  lp_if #(.N(2)) u1();           // 8 control: a parameter
  lp_if #(.W(8)) u2();           // 9 illegal: W is a localparam
  lp_if #(.WIDTH(16)) u3();      // 10 illegal: no parameter WIDTH
  mm #(.N(2)) m1();              // 11 control
  mm #(.W(8)) m2();              // 12 illegal: localparam of a module (control)
  mm #(.WIDTH(16)) m3();         // 13 illegal: no parameter WIDTH on a module (control)
endmodule
