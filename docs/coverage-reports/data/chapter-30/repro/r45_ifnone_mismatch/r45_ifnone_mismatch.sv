module top (input a, b, c, output out, out2);
  specify
    if (a) (b => out) = (2, 2);                    // 3
    ifnone (b => out) = (1, 1);                    // 4 control: same source and destination
    if (a) (b => out2) = (2, 2);                   // 5
    ifnone (c => out2) = (1, 1);                   // 6 ifnone with another source than the state-dependent path (30.4.4.4)
  endspecify
endmodule
