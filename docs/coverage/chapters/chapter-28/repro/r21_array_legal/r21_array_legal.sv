module leaf (input [1:0] p);
endmodule
module top;
  wire [3:0] o, a, b;
  wire o1, a1, b1;
  wire [7:0] w8;
  and g1 [3:0] (o, a, b);
  and g2 [0:3] (o, a, b);
  and g3 [2:2] (o1, a1, b1);
  and g5 [3:0] (o1, a1, b1);
  nand #2 x1 [0:1] (o[1:0], a[1:0], b[1:0]), y1 [2:3] (o[3:2], a[3:2], b[3:2]);
  leaf l1 [3:0] (w8);
  and u1 (o1, a1, b1), (o1, a1, b1);
endmodule
