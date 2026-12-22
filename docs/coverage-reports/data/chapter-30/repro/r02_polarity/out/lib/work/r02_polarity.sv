module top (input a, b, c, output q, q1, q2);
  specify
    (a => q) = 1;                        // 3 unknown polarity, parallel
    (b *> q) = 1;                        // 4 unknown polarity, full
    (c +*> q1) = 1;                      // 5 positive, full
    (c, b -*> q2) = 1;                   // 6 negative, full, two sources
  endspecify
endmodule
