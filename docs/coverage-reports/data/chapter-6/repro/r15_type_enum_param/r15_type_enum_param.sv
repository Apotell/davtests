typedef enum {A, B} ab_t;
module m_enum #(parameter type enum E = ab_t) ();
endmodule
module top();
  m_enum u();
endmodule
