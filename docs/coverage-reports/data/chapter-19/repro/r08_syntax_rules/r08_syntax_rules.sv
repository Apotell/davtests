module top(input logic clk);
  int v, w;
  covergroup cg1;
    e : coverpoint v;
    e.option.weight = 2;          // error: syntax error
  endgroup
  covergroup cg2;
    bit [3:0] coverpoint v;       // error: type without a label
  endgroup
  covergroup cg3 @(posedge clk);
    coverpoint v {
      bins s[] = default sequence;   // error: [] on default sequence
    }
  endgroup
  covergroup cg4;
    cpv : coverpoint v;
    cross cpv, v + w;             // error: expression in a cross
  endgroup
endmodule
