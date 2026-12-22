module top(input logic clk, input logic [7:0] r);
  logic [7:0] d;
  default clocking cb @(posedge clk);
    output d;
  endclocking
  assign cb.d = r;
  initial begin
    cb.d = r;
    assign cb.d = r;
    force cb.d = r;
    cb.d <= @(posedge clk) r;
    {cb.d[1], cb.d[0]} <= 2'b11;
    cb.d[0] <= 1'b1;
    cb.d[3:0] <= 4'h1;
    ##1 cb.d <= r;
  end
endmodule
