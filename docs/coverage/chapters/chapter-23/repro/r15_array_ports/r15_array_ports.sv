module sub(input logic [3:0] d [1:0], input logic s);
endmodule
module leafc(input logic i);
endmodule
module top;
  logic [3:0] a [1:0];
  logic [3:0] b [2:0];
  logic [3:0] c [1:0][1:0];
  logic s;
  logic [1:0] p2;
  logic [2:0] p3;
  sub u1(a, s);
  sub u2(b, s);
  sub u3(c, s);
  leafc ar1 [1:0] (p2);
  leafc ar2 [1:0] (p3);
endmodule
