module top (input clk, clr, output q);
  specify
    (clk => q) = 12;                               // 3
    specparam PATHPULSE$clk$q = (2);               // 4 control: reject limit only
    specparam PATHPULSE$clr$q = (2, 9);            // 5 illegal-looking but legal: reject and error limit (LRM Syntax 30-7)
  endspecify
endmodule
