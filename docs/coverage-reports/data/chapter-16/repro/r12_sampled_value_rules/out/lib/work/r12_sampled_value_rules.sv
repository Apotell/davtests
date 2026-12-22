module top;
  logic clk, clk2, a, y;
  int n = 2;
  sequence s; @(posedge clk) a; endsequence
  sequence s_lv; int x; (a, x = 1) ##1 $rose(x); endsequence
  a1: assert property (@(posedge clk) $past(a, 0));
  a2: assert property (@(posedge clk) $past(a, n));
  a3: assert property (@(posedge clk) $rose(s.matched));
  a4: assert property (@(posedge clk) $past(a, 2));
  always @(posedge clk) begin
    @(negedge clk2);
    y = $past(a, 5);
  end
  always @(posedge clk) begin
    automatic logic t = a;
    y = $past(a, 1, t);
  end
endmodule
