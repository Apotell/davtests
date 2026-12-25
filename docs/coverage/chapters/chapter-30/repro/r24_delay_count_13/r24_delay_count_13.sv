module top (input a, output q, output q2);
  specify
    (a => q) = (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12);        // 3 control: twelve values
    (a => q2) = (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13);   // 4 illegal: thirteen values
  endspecify
endmodule
