// Rule (b) of IEEE 1800-2023 Sec 3.14.2.3: design elements with no time
// information take the last `timescale of their compilation unit. A module
// with its own timeunit and timeprecision keeps them (Sec 3.14.2.1, 3.14.2.2).
`timescale 1us/1ns

module s_ts;
endmodule

module s_own;
  timeunit 100ps;
  timeprecision 10fs;
endmodule

package s_pkg;
endpackage

interface s_if;
endinterface

program s_prog;
endprogram
