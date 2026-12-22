module sub; endmodule
module top;
  sub u1();
  sub ua[0:1]();
  string s = "top.sdf";
  reg [8*7:1] f = "top.sdf";
  initial $sdf_annotate("top.sdf");
  initial $sdf_annotate("top.sdf", u1);
  initial $sdf_annotate(s, ua[1]);
  initial $sdf_annotate(f, , , "sdf.log");
  initial $sdf_annotate("top.sdf", u1, "cfg.txt", "sdf.log", "MAXIMUM", "1.6:1.4:1.2", "FROM_MTM");
endmodule
