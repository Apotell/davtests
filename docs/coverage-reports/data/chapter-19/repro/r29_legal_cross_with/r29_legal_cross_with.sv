module top(input logic clk);
  bit [3:0] a, b;
  covergroup cg @(posedge clk);
    cpa : coverpoint a;
    cpb : coverpoint b;
    x1 : cross cpa, cpb {
      bins eq = binsof(cpa) with (cpa == cpb);         // legal
    }
  endgroup
  covergroup cg2 @(posedge clk);
    cpa : coverpoint a;
    cpb : coverpoint b;
    x1 : cross cpa, cpb {
      bins eq2 = x1 with (cpa == cpb) matches 2;       // legal
      bins any = x1 with (cpa > cpb) matches $;        // legal
    }
  endgroup
  cg c = new;
  cg2 c2 = new;
endmodule
