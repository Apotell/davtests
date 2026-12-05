// A module that declares only its time precision: the unit comes from the
// default (IEEE 1800-2023 Sec 3.14.2.3 rule d). Compiled with
// -timescale=1ns/1ps.

module m_prec_only;
  timeprecision 1fs;
endmodule
