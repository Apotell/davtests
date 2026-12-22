module top(input logic clk, a, b);
  a1: assert property (@(posedge clk) a |=> b) $info("assert passed"); else $error("assert failed");
  initial begin
    $assertcontrol(4);                    // 4 legal: Off
    $assertcontrol(3, 15, 7, 0, top.a1);  // 5 legal: On for one assertion
    $assertcontrol(1, , , 0, a1);         // 6 legal: empty optional arguments
    $asserton;                            // 7 legal
    $assertoff(0, top);                   // 8 legal
    $assertkill(0, top.a1);               // 9 legal
    $assertpasson;                        // 10 legal
    $assertpassoff(0);                    // 11 legal
    $assertfailon;                        // 12 legal
    $assertfailoff(0, a1);                // 13 legal
    $assertnonvacuouson;                  // 14 legal
    $assertvacuousoff(0, a1);             // 15 legal
    $assertcontrol;                       // 16 illegal: control_type is required
    $assertcontrol("off");                // 17 illegal: control_type shall be an integer expression
  end
endmodule
