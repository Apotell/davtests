module top (input clk, d, output q, q1);
  specify
    (posedge clk => (q : d)) = 4;                  // 3 control: with a data source
    (posedge clk => q1) = 4;                       // 4 legal: the second form of parallel_edge_sensitive_path_description has no data source
  endspecify
endmodule
