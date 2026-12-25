`define ADD(a, b) \
  ((a) + \
   (b))
module m;
  localparam int P = `ADD(1, 2);
endmodule
