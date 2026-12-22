module s_wand(inout wand w);
endmodule
module s_wire(inout wire w);
endmodule
module s_uwire(inout uwire w);
endmodule
module top;
  wor n1;
  wire n2;
  wire n3;
  s_wand u1(n1);
  s_wand u2(n2);
  s_uwire u3(n3);
  s_wire u4(n3);
endmodule
