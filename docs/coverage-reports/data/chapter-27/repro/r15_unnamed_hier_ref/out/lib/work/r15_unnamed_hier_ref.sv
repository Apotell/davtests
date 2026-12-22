module m_loop;
  genvar i;
  for (i = 0; i < 2; i = i + 1) begin : b
    logic v;
  end
  for (i = 0; i < 2; i = i + 1)
    logic u;
  logic x, y, z;
  assign x = b[0].v;
  assign y = genblk2[0].u;
endmodule
module m_cond;
  if (1) begin : g
    logic v;
  end
  if (1) begin
    logic u;
  end
  logic x, y;
  assign x = g.v;
  assign y = genblk2.u;
endmodule
