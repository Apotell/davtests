module top;
  parameter int P = 1;
  int v;
  typedef struct { int a = P; } ok_t;  // control: constant default
  typedef struct { int a = v; } bad_t; // 7.2.2: the default is not a constant expression
endmodule
