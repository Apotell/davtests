module ctl (input a, output q);
  specify
    (a => q) = 1;                                  // 3 control: in a module
  endspecify
endmodule
program p (input a, output q);
  specify
    (a => q) = 1;                                  // 8 illegal: specify block in a program
  endspecify
endprogram
