checker check_in_context(logic test_sig, untyped clock = $inferred_clock, logic reset = $inferred_disable);
  a1: assert property (@clock disable iff (reset) test_sig);
endchecker
module top(input logic clk, rst);
  logic a, b;
  check_in_context my_check1(.test_sig(b), .clock(posedge clk), .reset(rst));
endmodule
