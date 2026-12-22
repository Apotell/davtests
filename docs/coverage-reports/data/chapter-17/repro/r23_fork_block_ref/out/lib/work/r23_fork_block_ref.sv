module top(input logic clk);
  int sv;
  initial fork : f int fv; join
  int m;
  always_ff @(posedge clk) m <= f.fv;
  checker c_ref(logic clk);
    bit t, s;
    always_ff @(posedge clk) t <= f.fv;
    always_ff @(posedge clk) s <= sv;
  endchecker
  c_ref i1(clk);
endmodule
