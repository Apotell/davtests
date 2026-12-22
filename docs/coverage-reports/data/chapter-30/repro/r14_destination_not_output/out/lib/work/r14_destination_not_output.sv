module top (input a, b, output q);
  wire w;
  specify
    (a => q) = 1;                                  // 4 control: output
    (a => b) = 1;                                  // 5 illegal: the destination is an input port
    (a => w) = 1;                                  // 6 illegal: the destination is not a port
  endspecify
endmodule
