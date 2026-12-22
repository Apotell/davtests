module top;
  wire #(1, 2, 3) w1;
  wire #(1:2:3, 4:5:6, 7:8:9) w2;
  wire #5 w3;
  tri0 t0;
  tri1 t1;
  supply0 s0;
  supply1 s1;
  wire (strong0, pull1) w4 = 1'b1;
  assign #(1, 2, 3) w1 = 1'b1;
  assign (weak0, weak1) w3 = 1'b0;
endmodule
