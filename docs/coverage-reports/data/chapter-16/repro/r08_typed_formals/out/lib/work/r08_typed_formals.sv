class C; endclass
module top;
  logic clk, a, b;
  sequence s_cls(C h); a ##1 b; endsequence
  sequence s_bits(bit [3:0] n); a ##n b; endsequence
  sequence s_int(int n); a ##n b; endsequence
  sequence s_seq(sequence q); q ##1 b; endsequence
  a1: assert property (@(posedge clk) s_int(2));
  a2: assert property (@(posedge clk) s_seq(a ##1 b));
endmodule
