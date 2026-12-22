module ctl (input a, output q);
  specify
    (a => q) = 1;                                  // 3 control: in a module
  endspecify
endmodule
specify
  specparam s = 1;                                 // 8 illegal: specify block outside a module
endspecify
