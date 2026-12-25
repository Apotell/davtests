module top (input a, b, output out, out2);
  specify
    showcancelled out2;                            // 3 control: before the path declaration
    (a => out2) = 1;
    (a => out) = 1;
    (b => out) = 2;
    showcancelled out;                             // 7 illegal: out is already in a path declaration (LRM example)
  endspecify
endmodule
