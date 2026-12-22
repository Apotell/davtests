module top;
  logic clk, a, b, c, d;
  always_ff @(posedge clk) begin
    a <= d;
    @(negedge clk) a <= 0;
  end
  always_ff @(posedge clk) begin
    #1 b <= d;
  end
  always_ff @(posedge clk iff d == 0 or posedge d)
    c <= d;
endmodule
// line 5: illegal, a second event control in always_ff (9.2.2.4)
// line 8: illegal, a blocking delay control in always_ff (9.2.2.4)
// lines 10-11: control, legal: one event control (the 9.2.2.4 example form)
