module sub #(parameter int W = 8, type T = int);
  localparam int L = 4;
  localparam type TL = int;
endmodule
typedef logic my_t;
module top;
  sub s();
  defparam s.W = 3;
  defparam s.L = 2;
  defparam s.T = my_t;
  defparam s.TL = my_t;
endmodule
