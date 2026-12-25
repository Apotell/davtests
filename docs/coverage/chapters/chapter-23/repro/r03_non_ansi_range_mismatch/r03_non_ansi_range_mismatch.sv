module ok(a);
  input [7:0] a;
  wire [7:0] a;
endmodule
module m1(a);
  input [7:0] a;
  wire [3:0] a;
endmodule
module m2(a);
  input [7:0] a;
  logic [0:7] a;
endmodule
module m3(a);
  output [7:0] a;
  reg a;
endmodule
