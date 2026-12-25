module m;
  wire data;
`define data 5
  localparam int P = `data;
  wire q = data;
endmodule
