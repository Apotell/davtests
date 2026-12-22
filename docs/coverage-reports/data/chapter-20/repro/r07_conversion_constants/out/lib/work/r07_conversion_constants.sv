module top;
  localparam int I = $rtoi(123.45);                    // 2 legal: constant expression
  localparam real R = $itor(123);                      // 3 legal
  localparam bit [63:0] B = $realtobits(1.5);          // 4 legal
  localparam real BR = $bitstoreal(64'h3FF8000000000000); // 5 legal
  localparam bit [31:0] S = $shortrealtobits(1.5);     // 6 legal
  localparam shortreal SR = $bitstoshortreal(32'h3FC00000); // 7 legal
  localparam logic signed [7:0] SG = $signed(8'hF0);   // 8 legal
  localparam logic [7:0] US = $unsigned(-8'sd16);      // 9 legal
  logic [I-1:0] v;                                     // 10 legal: I used as a constant
  int k;
  initial begin
    k = $rtoi(1.5, 2.5);                               // 13 illegal: one argument
    k = $itor();                                       // 14 illegal: one argument
  end
endmodule
