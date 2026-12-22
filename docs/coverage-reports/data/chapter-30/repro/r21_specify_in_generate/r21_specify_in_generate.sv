module top #(parameter P = 1) (input a, output q);
  if (P) begin : g
    specify
      (a => q) = 1;                                // 4 illegal: specify block in a generate block
    endspecify
  end
endmodule
