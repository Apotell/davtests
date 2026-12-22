module top;
  parameter P = 32;
  logic [31:0] a, b, c;
  logic [7:0] x;
  sub u1(.q({2{a[1:0]}}));
  assign b = { {32-P{1'b1}}, a[P-1:0] };
  assign c = { {{32-P{1'b1}}}, a[P-1:0] };
  initial begin
    x = {0{1'b1}};
    x = {2{a[3:0]}};
  end
endmodule
module sub(output logic [3:0] q);
  assign q = 0;
endmodule
// line 5: illegal, a replication connected to an output port (11.4.12.1)
// line 6: control, legal for P = 32 (the LRM's own example)
// line 7: illegal for P = 32, the zero replication appears alone within a concatenation (the LRM's own example, 11.4.12.1)
// line 9: illegal, a zero replication that is not within a concatenation with a positive-size operand (11.4.12.1)
// line 10: control, legal
