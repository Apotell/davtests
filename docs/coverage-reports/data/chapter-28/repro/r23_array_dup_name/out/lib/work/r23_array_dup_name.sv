module top;
  wire [3:0] o, a, b;
  wire [3:0] o2, a2, b2;
  nand #2 x_nand[0:3] (o, a, b), y_nand[4:7] (o2, a2, b2);
  nand #2 t_nand[0:3] (o, a, b), t_nand[4:7] (o2, a2, b2);
endmodule
