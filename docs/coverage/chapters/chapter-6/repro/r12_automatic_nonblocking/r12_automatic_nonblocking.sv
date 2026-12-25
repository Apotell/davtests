module top();
  logic clk;
  always @(posedge clk)
    for (int i = 0; i < 2; i++) i <= 1;
  initial begin
    automatic int k;
    k <= 1;
  end
endmodule
