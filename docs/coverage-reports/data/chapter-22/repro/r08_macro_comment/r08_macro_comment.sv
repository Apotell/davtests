`define C 7 // trailing comment
`define D 8 /* block comment */
module m;
  localparam int P = `C;
  localparam int Q = `D + 1;
endmodule
