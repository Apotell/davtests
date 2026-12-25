interface bus_if #(parameter int W = 8);
  logic [W-1:0] data, result;
  modport target (input data, output result);
endinterface
module proc (bus_if.target b);   // 5 the port type names the modport target of bus_if
endmodule
module top;
  bus_if #(16) b16();
  proc u1(.b(b16));
endmodule
