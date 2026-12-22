module top(input logic clk);
  bit [3:0] v;
  covergroup cg @(posedge clk);
    coverpoint v {
      bins t1 = (1 => 2 => 3);            // legal
    }
  endgroup
  covergroup cg2 @(posedge clk);
    coverpoint v {
      bins t2[] = (1,5 => 6,7);           // legal
      bins t3 = (3 [*3]);                 // legal
      bins t4 = (3 [-> 2] => 1);          // legal
      bins t5 = (1 => 3 [=2] => 4);       // legal
      bins sq = default sequence;         // legal
    }
  endgroup
  cg c = new;
  cg2 c2 = new;
endmodule
