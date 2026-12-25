module top (input a, output q, output q2);
  specify
    (a => q) = 1;                                  // 3 control: inside a specify block
  endspecify
  (a => q2) = 1;                                 // 5 illegal: a module path outside a specify block
endmodule
