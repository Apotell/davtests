// Rule (c) of IEEE 1800-2023 Sec 3.14.2.3: a module with no time information
// takes the compilation-unit scope's timeunit and timeprecision. Compiled with
// -fileunit, so this file is its own compilation unit.
timeunit 100ps;
timeprecision 10fs;

module s_cu;
endmodule
