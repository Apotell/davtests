module top;
  int x, s;
  initial begin
    randsequence (main)
      main : case (s)
               0 : p0;
               default : p1;
               default : p0;                     // 8: error, second default
             endcase;
      p0 : { x = 0; };
      p1 : { x = 1; };
    endsequence
  end
endmodule
