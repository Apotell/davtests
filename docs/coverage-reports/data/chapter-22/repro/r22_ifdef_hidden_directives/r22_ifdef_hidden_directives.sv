module m;
`ifdef NEVER
  // `endif
  wire hidden1;
  /* `else */
  wire hidden2;
`else
  wire taken;
`endif
endmodule
