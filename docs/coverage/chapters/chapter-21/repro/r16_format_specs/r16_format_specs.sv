module top;
  typedef struct { int x; int y; } st_t;
  st_t st;
  wire w;
  wire [3:0] vec;
  int a;
  real r;
  initial begin
    $display("%p %0p", st, st);   // legal (control)
    $display("%v", w);            // legal: a scalar reference (control)
    $display("%e %f %g", r, r, r);// legal (control)
    $display("%0d %5d %h %b %o %c %u %z", a, a, a, a, a, a, a, a); // legal (control)
    $display("%v", vec);          // illegal: %v needs a scalar reference
    $display("%s");               // illegal: no argument for %s
  end
endmodule
