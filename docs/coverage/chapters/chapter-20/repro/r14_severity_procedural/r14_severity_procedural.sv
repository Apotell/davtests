module top;
  int x = 1;
  initial begin
    $fatal;                        // 4 legal
    $fatal(0);                     // 5 legal
    $fatal(1, "x=%0d", x);         // 6 legal
    $error;                        // 7 legal
    $warning("w %0d", x);          // 8 legal
    $info();                       // 9 legal: empty list
    $fatal("no finish number");    // 10 illegal: first argument is a finish_number
    $fatal(3, "bad");              // 11 illegal: finish_number is 0, 1 or 2
  end
endmodule
