interface itf;
  logic c, d;
  modport mp (input c, d);
endinterface
module m (itf.mp ch);
  specify
    (ch.c => ch.d) = 3;          // 7 illegal: d is an input terminal
  endspecify
endmodule
module m2 (input c, input d);
  specify
    (c => d) = 3;                // 12 illegal: the same in a module (control)
  endspecify
endmodule
