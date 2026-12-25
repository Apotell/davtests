module top;
  logic clk, a, b;
  int x;
  task automatic tr(ref int r); endtask
  function void fv(int i); endfunction
  sequence s1; (a[*0:1], fv(1)) ##1 b; endsequence
  always @(posedge clk) begin
    automatic int k = 0;
    a1: assert property ((a, tr(k)) ##1 b);
  end
  sequence s2; int lv; (a, lv = x, tr(lv)) ##1 b; endsequence
  sequence s_ok; (a, fv(x)) ##1 b; endsequence
endmodule
