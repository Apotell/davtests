module top (input a, output out, out2);
  specify
    if (a) (a => out) = 1;                         // 3 control: an input port
    if (out) (a => out2) = 1;                      // 4 illegal (interpretation): an output port is not an allowed operand
  endspecify
endmodule
