module top(input logic clk);
  class C; int x; endclass
  C h = new;
  int da[];
  int sv;
  initial fork : f int fv; join
  checker c_ref(logic clk);
    bit v, w, t, s;
    always_ff @(posedge clk) v <= da[0];
    always_ff @(posedge clk) w <= h.x;
    always_ff @(posedge clk) t <= f.fv;
    always_ff @(posedge clk) s <= sv;
  endchecker
  c_ref i1(clk);
endmodule
