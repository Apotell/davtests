module top(input logic clk);
  bit [7:0] a, b;
  real r;
  int q[$];
  int fa[3];
  int aa[int];
  covergroup cg(int sq[$], int sf[3], int sa[int]) @(posedge clk);
    cpa : coverpoint a {
      bins mod3[] = {[0:255]} with (item % 3 == 0);   // legal
      bins even[] = cpa with (item % 2 == 0);         // legal: own name
      bins bad[] = cpb with (item > 1);               // error: other coverpoint
      bins s1[] = sq;                                 // legal: queue
      bins s2 = sf;                                   // legal: fixed array
      bins s3 = sa;                                   // error: associative array
    }
    cpb : coverpoint b;
    cpr : coverpoint r {
      bins rb = {[0.0:10.0]} with (item > 1.0);       // error: with on real bins
    }
  endgroup
  cg c = new(q, fa, aa);
endmodule
