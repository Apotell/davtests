module leaf #(parameter int P = 1, localparam int L = 2) ();
endmodule
module top;
  int v = 3;
  leaf u1();
  leaf u2();
  leaf u3();
  defparam u1.P = 5;
  defparam u2.P = v;
  defparam u1.Q = 1;
  defparam nosuch.P = 1;
  defparam u3.L = 9;
  defparam u3.P = u2.P;
endmodule
