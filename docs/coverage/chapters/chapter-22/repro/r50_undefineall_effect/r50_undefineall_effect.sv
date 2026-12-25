`define A 1
`define B 2
module m;
  localparam int P = `A;     // 4 control: A is defined
`undefineall
  localparam int Q = `B;     // 6 illegal: B is undefined
endmodule
