module top;
  logic [3:0] w;
  logic [1:0] p, q;
  initial begin
    {p, q} = 4'b0;
    {2{w[1:0]}} = 4'b0;
  end
endmodule
// line 5: control, legal: a concatenation on the left-hand side
// line 6: illegal, a replication on the left-hand side of an assignment (11.4.12.1)
