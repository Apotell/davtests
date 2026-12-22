// 40.4.8 (Figure 40-2): FSM specified with pragmas in comments
module m3;
reg[31:0] cs;
reg[31:0] /* tool enum MY_FSM */ ns;
reg[31:0] clk;
reg[31:0] rst;
// tool state_vector cs enum MY_FSM
parameter // tool enum MY_FSM
p1=10,
p2=11,
p3=12;
endmodule // m3
