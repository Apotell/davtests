module top(input a);
  logic [3:0] v;
  wire [3:0] n;
  initial begin
    force v[0] = 1;
    force v[2:1] = 0;
    force v = 0;
    force n[0] = 1;
    force n[3:2] = 0;
    force n = 0;
    release v;
    release n;
  end
endmodule
// line 5: illegal, a bit-select of a variable (10.6.2)
// line 6: illegal, a part-select of a variable (10.6.2)
// lines 7-12: control, legal: a variable, constant selects of a vector net, a net
