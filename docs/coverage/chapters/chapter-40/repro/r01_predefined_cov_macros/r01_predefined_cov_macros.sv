// 40.3.1: SV_COV_* are predefined `define macros
`define MY_OWN 7
module m;
  int own = `MY_OWN;          // control: a macro defined in this file
  int start = `SV_COV_START;  // expected 0
  int ok = `SV_COV_OK;        // expected 1
  int stmt = `SV_COV_STATEMENT; // expected 22
endmodule
