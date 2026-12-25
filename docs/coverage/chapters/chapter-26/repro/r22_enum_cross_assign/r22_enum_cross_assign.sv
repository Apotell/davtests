module m;
  typedef enum {A, B} e1_t;
  typedef enum {C, D} e2_t;
  e1_t a;
  e2_t v;
  initial begin
    v = D;               // 7 legal
    v = e2_t'(A);        // 8 legal: cast
    v = a;               // 9 illegal: another enum type, no cast
    v = A;               // 10 illegal: a literal of another enum type, no cast
  end
endmodule
