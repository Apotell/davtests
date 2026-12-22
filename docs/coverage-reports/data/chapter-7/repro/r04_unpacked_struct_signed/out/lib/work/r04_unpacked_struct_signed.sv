module top;
  typedef struct packed signed { int f1; logic f2; } ok_t; // control: legal
  typedef struct signed { int f1; logic f2; } bad_t;       // 7.2.1 example: illegal
endmodule
