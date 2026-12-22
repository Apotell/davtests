module leaf (input [1:0] p);
endmodule
module leaf2 (input [1:0] p, input q);
endmodule
module top;
  wire [8:0] w9;
  wire [7:0] o8, w8;
  wire [3:0] a4, b4;
  wire [2:0] w3;
  wire [6:0] w7;
  and g1 [3:0] (o8, a4, b4);
  and g2 [3:0] (a4, w3, b4);
  and g3 [3:0] (a4, a4, w3);
  and g4 [1:0] (a4, a4, b4);
  and g5 [3:0] (a4, a4, b4);
  leaf l1 [3:0] (w8);
  leaf l2 [3:0] (w7);
  leaf l3 [3:0] (w9);
  leaf2 l4 [3:0] (w8, w3);
endmodule
