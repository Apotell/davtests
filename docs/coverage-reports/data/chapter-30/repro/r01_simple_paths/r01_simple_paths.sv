module top (input a, b, c, d, input [3:0] v, w, output q, q1, q2, output [3:0] z, output [1:0] y);
  specparam tr = 3, tf = 4;
  specify
    (a => q) = 10;                       // 4 parallel, one value
    (b => q) = (12);                     // 5 parentheses
    (c, d *> q) = 18;                    // 6 full, two sources
    (a, b, c *> q1, q2) = 10;            // 7 multiple paths (30.4.6)
    (v => z) = (tr, tf);                 // 8 two vectors, same size
    (a *> z) = 1;                        // 9 scalar to vector, full
    (v *> y) = 2;                        // 10 vectors of different sizes, full
    (a => q1) = (1, 2, 3);               // 11 three values
    (b => q1) = (1, 2, 3, 4, 5, 6);      // 12 six values
    (c => q1) = (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12); // 13 twelve values
    (d => q1) = 1:2:3;                   // 14 min:typ:max
    (a => q2) = (1:2:3, 4:5:6);          // 15 two min:typ:max
    (b => q2) = -1;                      // 16 negative value
    (v[0] => z[1]) = 5;                  // 17 bit-selects
    (w[3:2] *> z[1:0]) = 5;              // 18 part-selects
  endspecify
endmodule
