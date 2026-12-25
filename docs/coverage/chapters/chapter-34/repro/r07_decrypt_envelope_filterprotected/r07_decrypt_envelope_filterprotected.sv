`pragma protect begin_protected
`pragma protect encrypt_agent = "agent"
`pragma protect data_method = "aes128-cbc"
`pragma protect encoding = (enctype = "base64", line_length = 76, bytes = 16)
`pragma protect data_block
AAAAAAAAAAAAAAAAAAAAAA==
`pragma protect end_protected
module top; m u(); endmodule
