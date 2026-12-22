timeunit 100ps / 10fs;
module a_dat;
  timeunit 1ms / 1us;
  int u, p;
  initial begin
    u = $timeunit;               // 6 legal: current scope
    p = $timeprecision;          // 7 legal
    u = $timeunit(b_dat.c1);     // 8 legal: a design element
    p = $timeprecision(b_dat.c1);// 9 legal
    u = $timeunit($root);        // 10 legal: simulation time unit
    p = $timeprecision($unit);   // 11 legal: compilation unit
  end
endmodule
module b_dat;
  c_dat c1 ();
endmodule
module c_dat;
endmodule
