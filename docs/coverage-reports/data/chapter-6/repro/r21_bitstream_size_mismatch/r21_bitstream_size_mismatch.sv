module top();
  struct {bit [7:0] a; shortint b;} sa;
  int b = int'(sa);
  typedef struct {logic [7:0] a; logic [7:0] b;} s_t;
  typedef logic [7:0] u_t [3];
  s_t s;
  u_t u;
  initial u = u_t'(s);
endmodule
