`timescale 10ns / 1ns
module top;
  time t;
  int unsigned s;
  real r;
  initial begin
    t = $time;             // 7 legal
    s = $stime;            // 8 legal
    r = $realtime;         // 9 legal
    t = $time(1);          // 10 illegal: time functions take no argument
    r = $realtime(t);      // 11 illegal: time functions take no argument
  end
endmodule
