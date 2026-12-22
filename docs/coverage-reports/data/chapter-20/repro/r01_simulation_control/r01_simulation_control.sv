module top;
  int n = 2;
  initial begin
    $stop;                 // 4 legal
    $stop(0);              // 5 legal
    $finish(n);            // 6 legal: an expression argument
    $exit;                 // 7 legal
    $exit();               // 8 legal: Syntax 20-1 allows empty parentheses
    $stop(1, 2);           // 9 illegal: at most one argument
    $exit(1);              // 10 illegal: $exit takes no argument
    $finish(3);            // 11 illegal (interpretation): the argument is 0, 1 or 2
  end
endmodule
