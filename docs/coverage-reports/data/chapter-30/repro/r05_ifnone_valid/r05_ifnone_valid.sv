module top (input a, b, i1, i2, input [1:0] opcode, input CLK, D, output out, output [3:0] o1, output Q);
  specify
    if (a) (b => out) = (1, 1);                    // 3
    ifnone (b => out) = (2, 2);                    // 4 valid: same source and destination
    if (opcode == 2'b01) (i1 => o1[0]) = (5.6, 8.0); // 5
    ifnone (i1 => o1[0]) = (15.0, 15.0);           // 6 valid
    if (a) (posedge CLK => (Q +: D)) = (1, 1);     // 7 edge-sensitive path with the ifnone below
    ifnone (CLK => Q) = (2, 2);                    // 8 valid (LRM Example 1)
  endspecify
endmodule
