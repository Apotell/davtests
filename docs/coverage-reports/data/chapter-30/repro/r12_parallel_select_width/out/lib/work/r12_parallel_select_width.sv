module top (input [7:0] v, output [7:0] z);
  specify
    (v[3:0] => z[3:0]) = 1;                        // 3 control: same width
    (v[3:0] => z[1:0]) = 1;                        // 4 illegal: 4 bits to 2 bits
  endspecify
endmodule
