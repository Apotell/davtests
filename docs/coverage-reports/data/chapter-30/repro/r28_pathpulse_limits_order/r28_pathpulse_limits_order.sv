module top (input clk, output q);
  specify
    (clk => q) = 12;                               // 3
    specparam PATHPULSE$ = (3);                    // 4 control: one limit for all paths
    specparam PATHPULSE$clk$q = (3, 7);            // 5 reject limit 3 and error limit 7, path-specific
  endspecify
endmodule
