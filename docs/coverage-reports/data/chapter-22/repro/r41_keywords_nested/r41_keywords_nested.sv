`begin_keywords "1800-2017"
`begin_keywords "1364-2001"
module a;
  reg [3:0] logic;           // 4 legal in 1364-2001
endmodule
`end_keywords
module b;
  logic [3:0] x;             // 8 legal again in 1800-2023
endmodule
`end_keywords
