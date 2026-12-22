module leaf;
endmodule
module top;
  program p;
    for (genvar i = 0; i < 2; i++) begin : g_ok
      initial ;
    end
    for (genvar j = 0; j < 2; j++) begin : g_bad
      leaf l1 ();
    end
  endprogram
endmodule
