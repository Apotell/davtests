module sub; endmodule
module top;
  sub u1();
  initial $sdf_annotate("top.sdf", u1, "cfg.txt", "sdf.log", "MAXIMUM", "1.6:1.4:1.2", "FROM_MTM");
  initial $sdf_annotate("top.sdf", u1, "cfg.txt", "sdf.log", "MAXIMUM", "1.6:1.4:1.2", "FROM_MTM", "extra");
endmodule
