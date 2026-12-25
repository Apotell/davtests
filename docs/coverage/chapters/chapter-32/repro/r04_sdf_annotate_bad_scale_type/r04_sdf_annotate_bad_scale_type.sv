module sub; endmodule
module top;
  sub u1();
  initial $sdf_annotate("top.sdf", u1, , , , , "FROM_TYPICAL");
  initial $sdf_annotate("top.sdf", u1, , , , , "FROM_NOWHERE");
endmodule
