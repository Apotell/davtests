module top;
  initial begin
    $timeformat;                     // 3 legal: no arguments
    $timeformat(-9, 5, " ns", 10);   // 4 legal
    $timeformat(2, -15, "", 20);     // 5 legal: both ends of the range
    $timeformat(3, 0, "", 20);       // 6 illegal: units_number 3 is out of range
    $timeformat(-9, -16, "", 20);    // 7 illegal: precision_number -16 is out of range
    $timeformat(-9, 5, " ns");       // 8 illegal: Syntax 20-5 needs all four arguments
  end
endmodule
