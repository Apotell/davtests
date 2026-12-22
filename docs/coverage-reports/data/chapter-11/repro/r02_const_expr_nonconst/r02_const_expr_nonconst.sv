module top;
  int v;
  localparam int W = 4;
  parameter int P1 = v + 1;
  parameter int P2 = W * 2 + $clog2(W);
  logic [v:0] bad;
  logic [W-1:0] ok;
endmodule
// line 4: illegal, a parameter value uses the variable v (11.2.1)
// line 6: illegal, a range bound uses the variable v (11.2.1)
// lines 5 and 7: control, legal constant expressions
