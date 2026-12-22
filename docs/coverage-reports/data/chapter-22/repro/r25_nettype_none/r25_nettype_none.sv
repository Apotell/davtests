module m0;
  wire a;
  assign c = a;              // 3 control: c is an implicit wire
endmodule
`default_nettype none
module sub(input p);
endmodule
module m;
  wire a, b;
  assign b = a;              // 10 control: both nets declared
  assign c = a;              // 11 illegal: c is not declared
  sub u1(.p(d));             // 12 illegal: d is not declared
endmodule
