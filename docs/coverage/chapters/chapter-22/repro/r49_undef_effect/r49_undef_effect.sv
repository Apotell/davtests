`define A 1
module m;
  localparam int P = `A;     // 3 control: A is defined
`undef A
  localparam int Q = `A;     // 5 illegal: A is undefined
endmodule
