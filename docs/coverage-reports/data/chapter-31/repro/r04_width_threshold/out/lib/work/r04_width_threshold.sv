module m(input clr);
  reg n;
  specify
    $width(negedge clr, 5, 0, n);
    $width(negedge clr, 5, , n);
    $width(negedge clr, 5, n);
  endspecify
endmodule
