module ok(input .p(a), input .q(b));
  logic a, b;
endmodule
module bad(input .p(a), input .p(b));
  logic a, b;
endmodule
