module top(input logic clk);
  bit [3:0] a, b;
  covergroup cg @(posedge clk);
    cpa : coverpoint a;
    cpb : coverpoint b;
    x1 : cross cpa, cpb {
      bins eq = binsof(cpa) with (cpa == cpb);         // legal
      bins eq2 = x1 with (cpa == cpb) matches 2;       // legal
      bins any = x1 with (cpa > cpb) matches $;        // legal
      bins bad1 = x2 with (cpa == cpb);                // error: another cross
      bins bad2 = x1 with (cpa < cpb) matches 0;       // error: not positive
    }
    x2 : cross cpa, cpb;
  endgroup
  cg c = new;
endmodule
