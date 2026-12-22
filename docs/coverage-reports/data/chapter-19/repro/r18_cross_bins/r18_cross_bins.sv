module top(input logic clk);
  int a;
  logic [7:0] b;
  covergroup cg @(posedge clk);
    cpa : coverpoint a {
      bins a1 = { [0:63] };
      bins a2 = { [64:127] };
      bins a3 = { [128:191] };
      bins a4 = { [192:255] };
    }
    cpb : coverpoint b {
      bins b1 = {0};
      bins b2 = { [1:84] };
      bins b3 = { [85:169] };
      bins b4 = { [170:255] };
    }
    c : cross cpa, cpb {
      bins c1 = ! binsof(cpa) intersect {[100:200]};     // legal
      bins c2 = binsof(cpa.a2) || binsof(cpb.b2);        // legal
      bins c3 = binsof(cpa.a1) && binsof(cpb.b4);        // legal
      ignore_bins ig = binsof(cpa.a3) && binsof(cpb.b1); // legal
      illegal_bins il = binsof(cpa.a4) && binsof(cpb.b3);   // legal
      bins bad = binsof(cpa.a9);                         // control: no bin a9
    }
  endgroup
  cg cv = new;
endmodule
