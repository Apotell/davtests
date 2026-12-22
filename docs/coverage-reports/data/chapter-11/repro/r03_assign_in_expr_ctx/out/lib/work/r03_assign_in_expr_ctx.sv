module top(input logic clk);
  logic a, b, c;
  wire w;
  assign w = (a = b);
  always @((a = b)) c = 1;
  initial begin
    assign c = (a = b);
    deassign c;
  end
  always_comb if ((a = b)) c = 0;
endmodule
// line 4: illegal, an assignment operator in an expression that is not within a procedural statement (11.3.6)
// line 5: illegal, an assignment operator in an event expression (11.3.6)
// line 7: illegal, an assignment operator in a procedural continuous assignment (11.3.6)
// line 10: control, legal: a parenthesized assignment in a procedural if condition
