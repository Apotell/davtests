module top (input a, output q, q2, q3);
  specify
  endspecify                                       // 3 empty block
  specify
    specparam t = 2;
    (a => q) = t;
  endspecify
  specify
    (a => q2) = 1;
  endspecify
  initial begin
    specify                                        // 13 illegal: inside a procedural block
      (a => q3) = 1;
    endspecify
  end
endmodule
