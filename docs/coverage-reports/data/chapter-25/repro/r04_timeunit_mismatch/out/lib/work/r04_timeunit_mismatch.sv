interface b_if;
  timeunit 1ns;
  timeprecision 1ps;
  logic x;
  timeunit 1ns;                  // 5 legal: repeats and matches
endinterface
interface a_if;
  timeunit 1ns;
  logic x;
  timeunit 1us;                  // 10 illegal: does not match the previous timeunit
endinterface
