timeunit 100ps / 10fs;
module top;
  initial begin
    $printtimescale($root);      // 4 legal
    $printtimescale($unit);      // 5 legal
    $printtimescale();           // 6 legal: empty parentheses (the 20.4.2 example)
  end
endmodule
