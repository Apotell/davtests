module top (input a, b, output out, out2);
  specify
    if (a == b) (a => out) = 1;                    // 3 control: equality is in Table 30-1
    if (a < b) (a => out2) = 1;                    // 4 illegal (interpretation): relational operators are not in Table 30-1
  endspecify
endmodule
