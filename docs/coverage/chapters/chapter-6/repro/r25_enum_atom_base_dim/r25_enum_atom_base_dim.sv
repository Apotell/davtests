module top();
  typedef int ti_t;
  typedef bit [2:0] t3_t;
  enum ti_t [3:0] {X0, X1} e_bad;
  enum t3_t [1:0] {V0, V1} e_ok;
endmodule
