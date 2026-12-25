module top(input logic clk);
  bit [3:0] a, b;
  real r;
  covergroup cg1 @(posedge clk);
    cpa : coverpoint a;
    cpb : coverpoint b;
    rp : coverpoint r { bins z = {[0.0:1.0]}; }
    x1 : cross cpa, cpb;            // legal
    x2 : cross a, b;                // legal: integral variables
    x3 : cross cpa, rp;             // legal: coverpoint of a real
    x4 : cross cpa, r;              // error: real variable
  endgroup
  covergroup cg2 @(posedge clk);
    cpc : coverpoint a;
    x5 : cross cpc, cpa;            // error: cpa belongs to cg1
  endgroup
  cg1 c1 = new;
  cg2 c2 = new;
  real cov;
  initial cov = c1.x1.get_coverage();   // legal
endmodule
