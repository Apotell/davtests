module top (input a, output q, output q2);
  wire w;
  specify
    (a => q) = 1;                                  // 4 control: input to output
    (q => q2) = 1;                                 // 5 illegal: the source is an output port
    (w => q2) = 1;                                 // 6 illegal: the source is not a port
  endspecify
endmodule
