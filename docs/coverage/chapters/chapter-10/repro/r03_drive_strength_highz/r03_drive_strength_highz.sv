module top(input a);
  wire w1, w3, w4;
  assign (highz1, highz0) w1 = a;
  assign (weak1, strong0) w3 = a;
  assign (strong0, strong1) #1 w4 = a;
endmodule
// line 3: illegal, (highz1, highz0) (10.3.4)
// line 4: control, legal: the two strengths in either order
// line 5: control, legal: the strength before the delay
