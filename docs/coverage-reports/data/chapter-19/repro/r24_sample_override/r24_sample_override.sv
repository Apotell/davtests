module top(input logic clk);
  bit a, c;
  int b;
  covergroup p_cg with function sample(bit a, int x);   // legal
    coverpoint x;
    cross x, a;
  endgroup : p_cg
  p_cg cg1 = new;
  covergroup g2 with function sample(bit s, int y);
    coverpoint y iff (s);             // legal: guard
    option.weight = y;                // error: sample formal in an option
  endgroup
  covergroup C1 (int v) with function sample (int v, bit b);   // error: v twice
    coverpoint v;
    option.per_instance = b;          // error: b only for a coverpoint
    option.weight = v;                // error: v is ambiguous
  endgroup
  covergroup g3 with function sample(output int o);   // error: output
    coverpoint o;
  endgroup
  property p1;
    int x;
    @(posedge clk) (a, x = b) ##1 (c, cg1.sample(a, x));   // legal
  endproperty
  c1 : cover property (p1);
  function automatic void F(int j);
    bit d;
    cg1.sample(d, j);                 // legal
  endfunction
endmodule
