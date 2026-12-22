module outer(input d, output q);
  wire w;
  module inner(input i, output o);
    assign o = i & w;
  endmodule
  inner u(d, q);
endmodule
module outer2;
  module np;
    wire z;
  endmodule
endmodule
module top;
  wire a, b;
  outer o1(a, b);
endmodule
