module top(input a);
  logic [3:0] v;
  logic q;
  wire w;
  initial begin
    assign v[0] = 1;
    assign v[1:0] = 0;
    assign w = 1;
    assign v = 0;
    assign {v, q} = 0;
    deassign v;
  end
endmodule
// line 6: illegal, a bit-select of a variable (10.6.1)
// line 7: illegal, a part-select of a variable (10.6.1)
// line 8: illegal, a net (10.6.1: a singular variable reference or a concatenation of variables)
// lines 9-11: control, legal
