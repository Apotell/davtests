module top (input a, output reg q, inout io, output wire n);
  specify
    (a => q) = 1;                                  // 3 variable destination
    (a => io) = 2;                                 // 4 inout destination
    (io => n) = 3;                                 // 5 inout source
  endspecify
endmodule
