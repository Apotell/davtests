module leaf(inout interconnect p);
endmodule
module top;
  interconnect n1;
  wire n2;
  leaf u1(n1);
  leaf u2(n2);
endmodule
