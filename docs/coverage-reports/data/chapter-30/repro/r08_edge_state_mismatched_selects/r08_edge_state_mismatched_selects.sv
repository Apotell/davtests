module top (input clk, reset, data, output [3:0] q);
  specify
    if (reset) (posedge clk => (q[3:0] : data)) = (10, 5);  // 3 part-select destination
    if (!reset) (posedge clk => (q[0] : data)) = (15, 8);   // 4 bit-select destination: illegal pair (LRM Example 4)
  endspecify
endmodule
