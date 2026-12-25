module top;
  typedef struct { int a = 1; int b; } ok_t;                   // control: legal default
  typedef struct { union { int x; int y; } u; int c = 2; } bad_t; // 7.2.2: struct containing a union
  ok_t v1;
  bad_t v2;
endmodule
