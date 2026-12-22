module top;
  wire a;
`pragma protect begin_protected
`pragma protect data_method = "aes128-cbc"
`pragma protect data_block
AAAAAAAAAAAAAAAAAAAAAA==
`pragma protect end_protected
  wire b;
endmodule
