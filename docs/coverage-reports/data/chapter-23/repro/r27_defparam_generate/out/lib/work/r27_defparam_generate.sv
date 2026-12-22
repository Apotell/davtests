module flop #(parameter int xyz = 0) ();
endmodule
module top;
  genvar i;
  for (i = 0; i < 4; i = i + 1) begin : somename
    flop my_flop();
    defparam somename[i+1].my_flop.xyz = i;
  end
endmodule
