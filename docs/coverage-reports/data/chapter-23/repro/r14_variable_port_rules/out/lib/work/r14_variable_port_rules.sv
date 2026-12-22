module sub_o(output logic o);
endmodule
module sub_io(inout wire w);
endmodule
module sub_ref(ref logic r);
endmodule
module top;
  logic v1, v2, v3, v4;
  int iv;
  wire n;
  sub_o u1(.o(v1));
  initial v1 = 1'b1;
  sub_o u2(.o(v2));
  assign v2 = 1'b1;
  sub_io u3(.w(v3));
  sub_ref u4();
  sub_ref u5(.r(iv));
  sub_ref u6(.r(v4));
  sub_o u7(.o(n));
  sub_o u8(.o(n));
endmodule
