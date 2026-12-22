module m;
endmodule
module top;
  int x;
  m m1 ();
  initial begin
    $printtimescale;             // 7 legal: current scope
    $printtimescale(m1);         // 8 legal: an instance
    $printtimescale(top.m1);     // 9 legal: a hierarchical name
    $printtimescale(nosuch);     // 10 illegal: no such design element
    $printtimescale(x);          // 11 illegal (interpretation): a variable is not a design element
    $printtimescale(1);          // 12 illegal: the argument is a hierarchical_identifier
  end
endmodule
