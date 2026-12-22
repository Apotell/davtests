module top (input clk, reset, cntrl, data, output [3:0] q);
  specify
    (posedge clk => (q[0] : data)) = (10, 5);       // 3 unique edge
    (negedge clk => (q[0] : data)) = (20, 12);      // 4 unique edge
    if (reset) (posedge clk => (q[1] : data)) = (15, 8);           // 5 unique condition
    if (!reset && cntrl) (posedge clk => (q[1] : data)) = (6, 2);  // 6 unique condition
  endspecify
endmodule
