module top (input a, output out, out2);
  specify
    pulsestyle_ondetect out2;                      // 3 control: before the path declaration
    (a => out2) = 1;
    (a => out) = 1;
    pulsestyle_onevent out;                        // 6 illegal: out is already in a path declaration
  endspecify
endmodule
