module top(input a);
  wire w;
  assign #1 (strong0, strong1) w = a;
endmodule
// line 3: illegal, the strength follows the delay (10.3.4: it shall precede any delay)
