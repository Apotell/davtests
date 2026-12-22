module top (input clk, clr, output q);
  specify
    (clk => q) = 12;                               // 3
    specparam PATHPULSE$ = 3;                      // 4 LRM 30.7.1 example form: no parentheses
    specparam PATHPULSE$clk$q = 5;                 // 5 same, path-specific
  endspecify
endmodule
