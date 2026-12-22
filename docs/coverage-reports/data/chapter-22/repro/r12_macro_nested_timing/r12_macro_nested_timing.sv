`define INNER 1
`define OUTER `INNER
`undef INNER
`define INNER 2
module m;
  localparam int P = `OUTER;
endmodule
