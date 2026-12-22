module top;
  logic clk, a;
  a1: assert property (@(posedge clk) eventually [1:$] a);
  a2: assert property (@(posedge clk) always [3:1] a);
  a3: assert property (@(posedge clk) nexttime [-1] a);
  a4: assert property (@(posedge clk) s_eventually [1:$] a);
  a5: assert property (@(posedge clk) always [1:$] a);
endmodule
