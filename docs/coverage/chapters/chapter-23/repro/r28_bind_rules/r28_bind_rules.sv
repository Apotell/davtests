interface ifc;
endinterface
module chk;
endmodule
module tgt_m;
endmodule
interface tgt_i;
endinterface
module top;
  tgt_m t1();
  tgt_i i1();
endmodule
bind tgt_m chk c2();
bind tgt_i ifc c3();
bind tgt_i chk c1();
