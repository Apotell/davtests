`define \esc_mac 5
`define plain 6
module m;
  localparam int P = `\esc_mac ;
  localparam int Q = `plain;
endmodule
