module top (input a, input [3:0] n, output q, q2);
  specify
    (a => q) = 4;                                  // 3 control: literal
    (a => q2) = n;                                 // 4 illegal: an input port is not a constant expression
  endspecify
endmodule
