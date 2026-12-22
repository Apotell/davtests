module top(input a);
  wire w2;
  assign (highz0, highz1) w2 = a;
endmodule
// line 3: illegal, (highz0, highz1) (10.3.4)
