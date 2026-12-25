module top;
  int x;
  if (1) begin : g_if
    initial x = 1;
  end
  for (genvar i = 0; i < 2; i++) begin : g_loop
    initial ;
  end
  generate
    initial x = 2;
  endgenerate
  $info("module level");
endmodule
