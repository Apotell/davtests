`define A
`define B
module m;
`ifdef (A && B)
  wire both;
`endif
`ifdef (A && !B)
  wire only_a;
`endif
`ifdef (A -> B)
  wire implies;
`endif
`ifndef (A || C)
  wire neither;
`endif
`ifdef A
  wire plain;
`endif
endmodule
