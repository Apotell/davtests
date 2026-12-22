module top;
  int x;
  initial begin
    randsequence (main)
      main : first := (-1) | or_p := 1;           // 5: error, negative weight
      first : repeat (-1) p0;                     // 6: error, negative repeat count
      or_p : rand join (2.0) p0 p1;               // 7: error, rand join value above 1.0
      p0 : { x = 0; };
      p1 : { x = 1; };
    endsequence
    randsequence (m2)
      m2 : { x = 2; } int_p;
      int int_p : { return; };                    // 13: error, return without a value
    endsequence
    randsequence (m3)
      m3 : a2 := 2 | b2;                          // 16: legal (control)
      a2 : repeat (2) b2;                         // 17: legal (control)
      b2 : rand join (0.5) c2 c2;                 // 18: legal (control)
      c2 : { x = 3; };
    endsequence
  end
endmodule
