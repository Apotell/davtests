module top (input a, clk, d, output out, q);
  specify
    ifnone (a => out) = (1, 1);                    // 3 control: simple
    ifnone (posedge clk => (q +: d)) = (1, 1);     // 4 illegal: ifnone takes only a simple path
  endspecify
endmodule
