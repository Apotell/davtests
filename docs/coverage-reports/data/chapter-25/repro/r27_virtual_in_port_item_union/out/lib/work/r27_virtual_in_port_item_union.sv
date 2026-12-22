interface bus_if;
  logic s;
endinterface
module m (virtual bus_if vp);          // 4 illegal: virtual interface as a port
endmodule
interface holder;
  virtual bus_if vi;                   // 7 illegal: virtual interface as an interface item
endinterface
module top;
  union { virtual bus_if v; int i; } u;  // 10 illegal: member of a union
endmodule
