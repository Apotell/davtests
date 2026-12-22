// 40.3.1: SV_COV_* are predefined `define macros

module m;
  int own = 7;          // control: a macro defined in this file
  int start = 0;  // expected 0
  int ok = 1;        // expected 1
  int stmt = 22; // expected 22
endmodule
