module top;
  typedef bit node;
  node [2:0] X;
  int signed Y;
  int d[];
  localparam string T1 = $typename(X);            // 6 legal
  localparam string T2 = $typename(logic [3:0]);  // 7 legal: a data type
  localparam string T3 = $typename(top.Y);        // 8 illegal: hierarchical reference in an elaboration-time constant
  localparam string T4 = $typename(d[0]);         // 9 illegal: element of a dynamic object
  string s;
  initial s = $typename(top.Y);                   // 11 legal: not an elaboration-time constant
endmodule
