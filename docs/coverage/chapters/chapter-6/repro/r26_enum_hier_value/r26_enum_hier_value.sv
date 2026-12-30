module top();
  parameter int K = 4;
  const int ci = 2;
  enum {H0 = top.K} e_hier;
  enum {W0 = ci} e_const;
endmodule
