interface bus_if;
  logic s;
  modport mp (input s);
endinterface
module sink (bus_if.mp p);
endmodule
module top;
  bus_if u_ok();
  sink s0 (.p(u_ok));            // 9 legal: control
  if (1) begin : g
    bus_if u_if();
  end
  sink s1 (.p(g.u_if));          // 13 illegal: resolves through a generate block
endmodule
