module leaf(input a, output y);
  assign y = a;
endmodule
module top(input i, output o1, output o2, output o3);
  leaf u (i, c1);
  assign o1 = c1;
  assign c2 = i;
  assign o2 = c2;
  buf b0 (c3, i);
  assign o3 = c3;
endmodule
