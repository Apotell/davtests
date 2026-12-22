module top (input a, output q, output q2);
  specify
    (a => q) = (1, 2, 3);                          // 3 control: three values
    (a => q2) = (1, 2, 3, 4, 5);                   // 4 illegal: five values
  endspecify
endmodule
