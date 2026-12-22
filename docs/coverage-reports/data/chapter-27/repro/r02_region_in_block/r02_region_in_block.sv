module m;
  generate
    logic ok;
  endgenerate
  if (1) begin : g
    generate
      logic a;
    endgenerate
  end
endmodule
