module top;
  typedef union tagged { int a; void b; } u_t;
  u_t t;
  int i;
  initial begin
    if (t matches tagged a 1.5) ;
    if (i matches tagged a .x) ;
    if (t matches tagged c .y) ;
    if (t matches tagged a 3) ;
  end
endmodule
