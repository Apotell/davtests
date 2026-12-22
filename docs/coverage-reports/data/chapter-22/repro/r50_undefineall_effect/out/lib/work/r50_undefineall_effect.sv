

module m;
  localparam int P = 1;     // 4 control: A is defined

  localparam int Q = HLC_MACRO_NOT_DEFINED:B!!!;     // 6 illegal: B is undefined
endmodule
