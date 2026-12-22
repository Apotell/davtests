module top (input a, output q, q1, q2);
  specify
    (a => q) = 1;                        // 3 control: unknown polarity
    (a - => q1) = 1;                     // 4 control: negative polarity, with a blank between - and =>
    (a -=> q2) = 1;                      // 5 negative polarity as in LRM 30.4.7.3
  endspecify
endmodule
