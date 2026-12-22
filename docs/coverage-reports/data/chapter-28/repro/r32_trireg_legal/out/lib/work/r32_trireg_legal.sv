module top;
  trireg (large) #(0, 0, 50) cap1;
  trireg (small) cap2;
  trireg (medium) #(1, 2) cap3;
  trireg cap4;
  wire a, c;
  nmos n1 (cap1, a, c);
endmodule
