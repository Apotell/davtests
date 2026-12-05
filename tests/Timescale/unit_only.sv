// A module that declares only its time unit: the precision comes from the
// default (IEEE 1800-2023 Sec 3.14.2.3, "If a timeprecision is not specified
// in the current time scope, then the time precision shall be determined
// following the same precedence as with time units"). The nested module
// inherits the unit (rule a). Compiled with -timescale=1ns/1ps.

module m_unit_only;
  timeunit 10ns;
  module m_unit_inner;
  endmodule
endmodule
