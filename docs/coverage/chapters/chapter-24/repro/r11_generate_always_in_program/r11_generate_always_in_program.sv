module top;
  program p;
    int x;
    if (1) begin : g_ok
      initial x = 1;
    end
    if (1) begin : g_bad
      always @(x) x = 0;
    end
  endprogram
endmodule
