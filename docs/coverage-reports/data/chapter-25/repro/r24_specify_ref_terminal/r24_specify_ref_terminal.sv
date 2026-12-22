interface itf;
  logic c, q, r;
  modport mp (input c, output q, ref r);
endinterface
module m (itf.mp ch);
  specify
    (ch.r => ch.q) = 3;          // 7 illegal: ref terminal of a modport
  endspecify
endmodule
module m2 (input c, output q, ref logic r);
  specify
    (r => q) = 3;                // 12 illegal: ref port of a module
  endspecify
endmodule
