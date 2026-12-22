module top;
  int seed;
  real rseed;
  logic [3:0] lseed;
  int r;
  initial begin
    r = $random;              // 7 legal
    r = $random(seed);        // 8 legal
    r = $random(lseed);       // 9 legal: integral variable
    r = $random(5);           // 10 illegal: seed shall be an integral variable
    r = $random(rseed);       // 11 illegal: real is not integral
    r = $random(seed + 1);    // 12 illegal: an expression, not a variable
  end
endmodule
