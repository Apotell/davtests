module top (input clk, input [3:0] clkv, input d, output q, output [3:0] qv, output q2);
  specify
    (posedge clk => (q +: d)) = (10, 8);          // 3 positive polarity, data source
    (negedge clkv[0] => (q -: d)) = (10, 8);      // 4 negative polarity
    (clk => (q : d)) = (10, 8);                   // 5 no edge identifier
    (edge clk => (q : d)) = 3;                    // 6 edge identifier
    (posedge clk => q) = 4;                       // 7 no data source
    (posedge clk *> q, q2) = 4;                   // 8 full, list of destinations
    (negedge clkv *> (qv : d)) = 5;               // 9 full, data source, vector
    (posedge clk => (qv[2] : d)) = (6, 7);        // 10 bit-select destination
  endspecify
endmodule
