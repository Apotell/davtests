module top;
  logic [3:0] a, b;
  logic [7:0] x;
  logic y;
  initial begin
    x = {1, a};
    x = {a, 'hF};
    x = {4'd1, a};
    y = {a, b}[5];
    x[3:0] = {a, b}[3:0];
  end
endmodule
// lines 6-7: illegal, unsized constant numbers in a concatenation (11.4.12)
// line 8: control, legal: a sized constant in a concatenation
// lines 9-10: legal, a bit-select and a part-select of a concatenation on the right-hand side (11.4.12)
