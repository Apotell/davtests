module m;
  genvar i;
  logic [3:0] w;
  for (i = 0; i < 4; i = i + 1) begin : blk
    localparam int K = i;
    assign w[i] = 1'b0;
  end
  logic [31:0] L;
  assign L = blk[2].i;
endmodule
