module top(input logic clk);
  bit [3:0] v;
  real r;
  covergroup cg @(posedge clk);
    coverpoint v {
      bins t1 = (1 => 2 => 3);            // legal
      bins t2[] = (1,5 => 6,7);           // legal
      bins t3 = (3 [*3]);                 // legal
      bins t4 = (3 [-> 2] => 1);          // legal: single bin
      bins t5 = (1 => 3 [=2] => 4);       // legal: single bin
      bins sq = default sequence;         // legal
      bins e1[] = (3 [=2]);               // error: [] with unbounded length
      bins e2[] = (3 [-> 2]);             // error: [] with unbounded length
      bins e3 = (3 [*0]);                 // error: length 0
    }
    cpr : coverpoint r {
      bins rb = {[0.0:1.0]};
      bins rt = (1.0 => 2.0);             // error: real transition bin
    }
  endgroup
  cg c = new;
endmodule
