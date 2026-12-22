module top (input a, b, output out, out2);
  specify
    if (a) (a => out) = 1;                         // 3 control
    if ({2{a}} == 2'b11) (b => out2) = 1;          // 4 replication operand (Table 30-1)
  endspecify
endmodule
