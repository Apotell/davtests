module top (input a, output q, q1, q2);
  specify
    (a => q) = 1;                        // 3 control: unknown polarity
    (a + => q1) = 1;                     // 4 control: positive polarity, with a blank between + and =>
    (a +=> q2) = 1;                      // 5 positive polarity as in LRM 30.4.7.2
  endspecify
endmodule
