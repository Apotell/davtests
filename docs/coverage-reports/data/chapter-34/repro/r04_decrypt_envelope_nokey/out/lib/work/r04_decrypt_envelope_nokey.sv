
`pragma protect encrypt_agent = "agent"
`pragma protect data_method = "aes128-cbc"
`pragma protect encoding = (enctype = "base64", line_length = 76, bytes = 16)
`pragma protect data_block
AAAAAAAAAAAAAAAAAAAAAA==

module top; m u(); endmodule
