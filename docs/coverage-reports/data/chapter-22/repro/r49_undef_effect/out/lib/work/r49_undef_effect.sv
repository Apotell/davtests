
module m;
  localparam int P = 1;     // 3 control: A is defined

  localparam int Q = HLC_MACRO_NOT_DEFINED:A!!!;     // 5 illegal: A is undefined
endmodule
