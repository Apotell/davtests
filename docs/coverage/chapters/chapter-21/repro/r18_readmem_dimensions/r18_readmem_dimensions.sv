module top;
  logic [7:0] m2 [0:3][0:3];
  int dq [];
  int q [$];
  int aa_i [int];
  int aa_s [string];
  initial begin
    $readmemh("f.mem", m2);                 // legal (control)
    $readmemh("f.mem", m2[1]);              // legal: higher dimension given as an index (control)
    $readmemh("f.mem", m2[1][0:3]);         // legal: lowest dimension as a slice (control)
    $readmemh("f.mem", dq);                 // legal: dynamic array (control)
    $readmemh("f.mem", q);                  // legal: queue (control)
    $readmemh("f.mem", aa_i);               // legal: integral index (control)
    $readmemh("f.mem", m2[0:1]);            // illegal: a higher dimension given as a range
    $readmemh("f.mem", m2[1][0:3], 0, 9);   // illegal: finish address outside the slice
    $readmemh("f.mem", aa_s);               // illegal: associative array with a string index
  end
endmodule
