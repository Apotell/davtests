module top;
  localparam int W = $clog2(16);          // 2 legal: constant expression
  localparam int Z = $clog2(0);           // 3 legal: 0
  localparam real S = $sqrt(16.0);        // 4 legal
  localparam real P = $pow(2.0, 3.0);     // 5 legal
  localparam real T = $tanh(0.5);         // 6 legal
  logic [W-1:0] addr;                     // 7 legal: W used as a constant
  real r;
  initial begin
    r = $sin(0.5) + $cos(0.5) + $tan(0.5);      // 10 legal
    r = $asin(0.5) + $acos(0.5) + $atan(0.5);   // 11 legal
    r = $sinh(0.5) + $cosh(0.5);                // 12 legal
    r = $asinh(0.5) + $acosh(1.5) + $atanh(0.5);// 13 legal
    r = $sqrt(1.0, 2.0);                        // 14 illegal: one argument
    r = $pow(2.0);                              // 15 illegal: two arguments
    r = $clog2();                               // 16 illegal: one argument
  end
endmodule
