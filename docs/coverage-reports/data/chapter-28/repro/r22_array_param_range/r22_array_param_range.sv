module top;
  parameter N = 3;
  localparam M = 1;
  wire [3:0] o, a, b;
  wire [1:0] p, q, r;
  and g1 [3:0] (o, a, b);
  and g2 [N:0] (o, a, b);
  and g3 [M:0] (p, q, r);
  and g4 [1+2:0] (o, a, b);
endmodule
