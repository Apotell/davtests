module m(input clr);
  specify
    $width(negedge clr, 5, 0);
    $width(negedge clr, 5);
  endspecify
endmodule
