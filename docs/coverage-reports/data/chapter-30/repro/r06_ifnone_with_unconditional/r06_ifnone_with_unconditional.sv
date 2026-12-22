module top (input a, b, output out, output out2);
  specify
    if (a) (b => out2) = (2, 2);                   // 3 control: ifnone alone for out2
    ifnone (b => out2) = (1, 1);                   // 4 control
    if (a) (b => out) = (2, 2);                    // 5
    if (b) (a => out) = (2, 2);                    // 6
    ifnone (a => out) = (1, 1);                    // 7 ifnone for (a => out)
    (a => out) = (1, 1);                           // 8 illegal: unconditional path for the same module path
  endspecify
endmodule
