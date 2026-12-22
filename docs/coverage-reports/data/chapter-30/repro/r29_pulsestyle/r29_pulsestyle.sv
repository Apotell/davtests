module top (input a, output out, out2, out3);
  specify
    pulsestyle_onevent out;                        // 3
    pulsestyle_ondetect out2, out3;                // 4
    showcancelled out;                             // 5
    noshowcancelled out2, out3;                    // 6
    (a => out) = 1;
    (a => out2) = 1;
    (a => out3) = 1;
  endspecify
endmodule
