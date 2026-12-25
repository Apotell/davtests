module top (input [3:0] v, input [1:0] n, input s, output [3:0] z, output [7:0] w, output t);
  specify
    (v => z) = 1;                                  // 3 control: same width
    (v => w) = 1;                                  // 4 illegal: 4 bits to 8 bits
    (n => z) = 1;                                  // 5 illegal: 2 bits to 4 bits
    (s => z) = 1;                                  // 6 illegal: 1 bit to 4 bits
    (v => t) = 1;                                  // 7 illegal: 4 bits to 1 bit
    (s => t) = 1;                                  // 8 control: scalar to scalar
  endspecify
endmodule
