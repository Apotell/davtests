module sub; endmodule
module top;
  sub u1();
  initial $sdf_annotate("top.sdf", u1, , , "TYPICAL");
  initial $sdf_annotate("top.sdf", u1, , , "MEDIUM");
endmodule
