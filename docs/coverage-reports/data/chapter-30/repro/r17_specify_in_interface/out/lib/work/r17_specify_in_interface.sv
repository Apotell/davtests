module ctl (input a, output q);
  specify
    (a => q) = 1;                                  // 3 control: in a module
  endspecify
endmodule
interface ifc (input a, output q);
  specify
    (a => q) = 1;                                  // 8 illegal: specify block in an interface
  endspecify
endinterface
