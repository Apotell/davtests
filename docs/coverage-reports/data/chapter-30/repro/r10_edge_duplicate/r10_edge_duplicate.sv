module top (input clk, reset, data, output [3:0] q);
  specify
    if (reset) (posedge clk => (q[0] : data)) = (10, 5);   // 3
    if (reset) (posedge clk => (q[0] : data)) = (15, 8);   // 4 same edge and condition as line 3 (interpretation)
  endspecify
endmodule
